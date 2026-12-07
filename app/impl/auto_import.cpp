// SPDX-License-Identifier: GPL-3.0-or-later
// daemon.app / auto_import - includes and imports without typing them: clangd proposes headers (its header insertion), the
// project's own modules are indexed here (clangd only sees what is already imported), Alt+Enter fixes an undeclared name and
// Ctrl+Shift+I tidies the block.
module daemon.app;
import std;
import daemon.base.util;
import darksister.input;
import daemon.text.buffer;
import daemon.text.document;
import darksister.geometry;
import daemon.services.lsp;
import daemon.services.cmake;
import daemon.services.imports;
using namespace darksister;
namespace fs = std::filesystem;

namespace ide {

namespace {

// "app" of "app:part"
std::string moduleBase(const std::string& m) { return m.substr(0, m.find(':')); }

// The name of `module` as a file of module `own` would import it ("" when it cannot: someone else's partition).
std::string importable(const std::string& module, const std::string& own) {
    const auto colon = module.find(':');
    if (colon == std::string::npos) return module;
    return !own.empty() && moduleBase(own) == module.substr(0, colon) ? module.substr(colon) : std::string();
}

// The name between the first pair of quotes: "Use of undeclared identifier 'Foo'".
std::string quoted(const std::string& message) {
    const auto a = message.find('\'');
    const auto b = a == std::string::npos ? a : message.find('\'', a + 1);
    return b == std::string::npos ? std::string() : message.substr(a + 1, b - a - 1);
}

}  // namespace

void App::scanModuleSymbols() {
    const std::uint64_t seq = ++moduleScanSeq_;
    std::vector<std::pair<std::string, fs::path>> units;
    for (const auto& m : modules_)
        if (m.interface && m.name != "std" && m.name != "std.compat") units.emplace_back(m.name, m.path);
    if (units.empty()) { moduleSymbols_.clear(); moduleInfos_.clear(); ++moduleInfoStamp_; return; }
    spawn([this, seq, units = std::move(units)]() -> std::function<void()> {
        std::vector<imports::Symbol> all;
        std::map<std::string, imports::ModuleInfo> infos;
        for (const auto& [name, path] : units) {
            if (auto text = readFile(path)) {
                auto syms = imports::exportedSymbols(*text, name);
                all.insert(all.end(), syms.begin(), syms.end());
                infos[name] = imports::moduleInfo(*text, name);
            }
        }
        return [this, seq, all = std::move(all), infos = std::move(infos)]() mutable {
            if (seq != moduleScanSeq_) return;
            moduleSymbols_ = std::move(all);
            moduleInfos_ = std::move(infos);
            ++moduleInfoStamp_;
        };
    });
}

void App::addDependency(Document& d, const std::string& header, const std::string& module) {
    const std::string text = d.buf.text();
    std::optional<imports::Insertion> ins;
    std::string what;
    std::string mod = module;
    // in a module unit the standard library comes from `import std;`, not from a header
    if (mod.empty() && imports::isStandardHeader(header) && !imports::moduleOf(text).empty() && findModule("std")) mod = "std";
    if (!mod.empty()) { ins = imports::addImport(text, mod); what = "import " + mod; }
    else if (!header.empty()) { ins = imports::addInclude(text, header); what = "#include " + header; }
    if (!ins) return;
    const Pos cursor = d.cursor, anchor = d.anchor;
    const int lines = static_cast<int>(std::ranges::count(ins->text, '\n'));
    d.buf.breakGroup();
    int at = ins->line;
    if (at >= d.buf.lineCount()) {   // after the last line
        const Pos end = d.buf.end();
        d.buf.replace(end, end, "\n" + ins->text.substr(0, ins->text.size() - 1), {cursor, anchor});
    } else {
        d.buf.replace({at, 0}, {at, 0}, ins->text, {cursor, anchor});
    }
    d.buf.breakGroup();
    auto shift = [&](Pos p) { if (p.line >= at) p.line += lines; return d.buf.clamp(p); };
    d.cursor = shift(cursor);
    d.anchor = shift(anchor);
    if (static_cast<float>(at) * lh() < d.targetY) {   // inserted above what is on screen: the view does not jump
        d.targetY += static_cast<float>(lines) * lh();
        d.scrollY = d.targetY;
    }
    setMessage("Added " + what, false, 2);
    dirty_ = true;
}

void App::addModuleItems(Document& d, Pos at, std::vector<LspCompletion>& items) {
    if (!cfgB("cpp.autoImport") || moduleSymbols_.empty() || !isCppDoc(d)) return;
    const std::string text = d.buf.text();
    if (!imports::usesModules(text)) return;
    std::string prefix;
    bool member = false;
    const std::string key = compScopeKey(d, at, prefix, member);
    if (member) return;
    std::string qualifier = key.substr(key.find('|') + 1);
    if (qualifier.ends_with("::")) qualifier.resize(qualifier.size() - 2);
    if (qualifier.empty() && prefix.size() < 2) return;
    const auto imported = imports::importsOf(text);
    const std::string own = imports::moduleOf(text);
    std::unordered_set<std::string> offered;
    for (const auto& it : items) offered.insert(it.filterText);
    int added = 0;
    for (const auto& s : moduleSymbols_) {
        if (added >= 200) break;
        if (offered.contains(s.name)) continue;
        const std::string name = importable(s.module, own);
        if (name.empty() || s.module == own || std::ranges::find(imported, name) != imported.end()) continue;
        if (!qualifier.empty() && s.ns != qualifier && !s.ns.ends_with("::" + qualifier)) continue;
        if (qualifier.empty() && matchScore(prefix, s.name) < 0) continue;
        LspCompletion c;
        c.label = c.filterText = s.name;
        c.kind = s.kind;
        // written in full when the file is not inside that namespace
        const bool needsNs = qualifier.empty() && !s.ns.empty() && text.find("namespace " + s.ns) == std::string::npos;
        c.insertText = needsNs ? s.ns + "::" + s.name : s.name;
        if (needsNs) c.label = s.ns + "::" + s.name;
        c.module = name;
        c.sortText = "~" + s.name;   // after what clangd knows
        items.push_back(std::move(c));
        ++added;
    }
}

void App::applyFix(const LspFix& fix) {
    if (docs_.empty()) return;
    Document& d = doc();
    std::vector<LspEdit> edits;
    std::string header;
    for (const auto& e : fix.edits) {
        const auto inc = e.text.find("#include ");
        if (inc != std::string::npos) {   // placed by our own sorted insertion (and as `import std;` in module units)
            const auto b = inc + 9, nl = e.text.find('\n', b);
            header = e.text.substr(b, nl == std::string::npos ? std::string::npos : nl - b);
        } else edits.push_back(e);
    }
    std::ranges::sort(edits, [](const LspEdit& a, const LspEdit& b) { return std::pair(a.line, a.col) > std::pair(b.line, b.col); });   // bottom up
    for (const auto& e : edits) {
        if (e.line >= d.buf.lineCount()) continue;
        const Pos from{e.line, byteColFromUtf16(d.buf.line(e.line), e.col)};
        const int el = std::min(e.endLine, d.buf.lineCount() - 1);
        const Pos to{el, byteColFromUtf16(d.buf.line(el), e.endCol)};
        d.buf.breakGroup();
        const Pos end = d.buf.replace(from, to, e.text, {d.cursor, d.anchor});
        d.cursor = d.anchor = end;
    }
    if (!header.empty()) addDependency(d, header, "");
    scrollToCursor_ = true;
    dirty_ = true;
}

bool App::mayNeedImport(const std::string& m) {
    for (const char* k : {"undeclared identifier", "Unknown type name", "unknown type name", "No type named", "no type named", "No member named", "no member named",
                          "No template named", "no template named", "was not declared", "is not a member", "does not name a type", "has not been declared"})
        if (m.find(k) != std::string::npos) return true;
    return false;
}

void App::quickFix() {
    if (docs_.empty()) return;
    Document& d = doc();
    if (!isCppDoc(d)) return;
    std::vector<LspDiag> here;
    if (auto it = diags_.find(d.path); it != diags_.end())
        for (const auto& g : it->second)
            if (g.line <= d.cursor.line && d.cursor.line <= g.endLine) here.push_back(g);
    if (auto it = unusedIncludes_.find(d.path); it != unusedIncludes_.end())   // Alt+Enter on a greyed include removes it
        for (const auto& g : it->second) if (g.line == d.cursor.line) here.push_back(g);
    if (here.empty() && unusedLines(d).contains(d.cursor.line)) {   // a greyed import
        const int line = d.cursor.line;
        d.buf.breakGroup();
        if (line + 1 < d.buf.lineCount()) d.buf.replace({line, 0}, {line + 1, 0}, "", {d.cursor, d.anchor});
        else d.buf.replace({line, 0}, d.buf.end(), "", {d.cursor, d.anchor});
        d.buf.breakGroup();
        d.cursor = d.anchor = d.buf.clamp({line, 0});
        setMessage("Removed the unused import (Ctrl+Z brings it back)", false, 3);
        dirty_ = true;
        return;
    }
    if (here.empty()) { setMessage("Nothing to fix on this line", false, 2); return; }
    runFixes(std::move(here));
}

void App::runFixes(std::vector<LspDiag> here) {
    if (docs_.empty()) return;
    const Document* dp = &doc();
    collectFixes(doc(), std::move(here), [this, dp](std::vector<FixOption> options) {
        if (docs_.empty() || &doc() != dp) return;
        if (options.empty()) { setMessage("No quick fix for this problem", false, 2.5f); return; }
        if (options.size() == 1) { options.front().run(); return; }
        std::vector<std::tuple<std::string, std::string, bool, std::function<void()>>> entries;
        for (const auto& o : options) entries.emplace_back(o.title, "", false, o.run);
        float x = 0, top = 0;
        if (!anchorPoint(dp, doc().cursor, x, top)) { x = L_.textX; top = L_.editor.y; }
        openCustomMenu(x, top + lh() + 2 * S(), entries);
        dirty_ = true;
    });
}

void App::fixProblem(const Problem& p) {
    gotoProblem(p);
    if (docs_.empty() || !isCppDoc(doc())) return;
    Document& d = doc();
    LspDiag g;
    g.line = std::clamp(p.line - 1, 0, d.buf.lineCount() - 1);
    g.endLine = g.line;
    g.col = utf16Col(d.buf.line(g.line), std::max(0, p.col - 1));
    g.endCol = g.col + 1;
    g.message = p.message;
    g.severity = 1;
    if (auto it = diags_.find(d.path); it != diags_.end())   // the server's own copy matches its fixes better
        for (const auto& x : it->second)
            if (x.line == g.line && x.message == p.message) { g = x; break; }
    runFixes({g});
}

void App::collectFixes(Document& d, std::vector<LspDiag> here, std::function<void(std::vector<FixOption>)> done) {
    auto options = std::make_shared<std::vector<FixOption>>();
    // names a module of the project exports
    const std::string text = d.buf.text(), own = imports::moduleOf(text);
    const auto imported = imports::importsOf(text);
    for (const auto& g : here) {
        const std::string name = quoted(g.message);
        if (name.empty()) continue;
        const std::string& line = d.buf.line(std::min(g.line, d.buf.lineCount() - 1));
        for (const auto& s : moduleSymbols_) {
            // the name itself, or `ns::name` when the message only knows that the namespace is missing
            const bool viaNamespace = (s.ns == name || s.ns.starts_with(name + "::")) && line.find("::" + s.name) != std::string::npos;
            if (s.name != name && !viaNamespace) continue;
            const std::string mod = importable(s.module, own);
            if (mod.empty() || s.module == own || std::ranges::find(imported, mod) != imported.end()) continue;
            const std::string title = "Add import " + mod + "   (" + (s.ns.empty() ? s.name : s.ns + "::" + s.name) + ")";
            if (std::ranges::any_of(*options, [&](const FixOption& o) { return o.title == title; })) continue;
            options->push_back({title, [this, mod] { if (!docs_.empty()) addDependency(doc(), "", mod); }});
        }
    }
    auto present = [options, done = std::move(done)] { done(*options); };
    auto target = lspTarget(d, d.cursor);
    if (!target) { present(); return; }
    // clangd matches its fixes to the diagnostics it published for the whole line
    int col = here.front().col, endCol = here.front().endCol, line = here.front().line, endLine = here.front().endLine;
    for (const auto& g : here) { line = std::min(line, g.line); endLine = std::max(endLine, g.endLine); }
    // The server only has an include fix when its index was ready at the time it parsed the file. When it has none, completion
    // at the unknown name still knows which header provides it.
    std::string wanted;
    Pos wantedEnd{};
    for (const auto& g : here) {
        const std::string name = quoted(g.message);
        if (name.empty() || g.line >= d.buf.lineCount()) continue;
        const std::string& ln = d.buf.line(g.line);
        for (auto at = ln.find(name); at != std::string::npos; at = ln.find(name, at + 1)) {
            const std::size_t end = at + name.size();
            if ((at && identChar(ln[at - 1])) || (end < ln.size() && identChar(ln[end]))) continue;
            wanted = name;
            wantedEnd = {g.line, static_cast<int>(end)};
            break;
        }
        if (!wanted.empty()) break;
    }
    const auto completionTarget = wanted.empty() ? std::nullopt : lspTarget(d, wantedEnd);
    target->c->codeActions(target->path, line, col, endLine, endCol, here, [this, options, present, completionTarget, wanted](std::vector<LspFix> fixes) {
        for (auto& f : fixes) {
            const std::string title = f.title;
            options->push_back({title, [this, f = std::move(f)] { applyFix(f); }});
        }
        if (!options->empty() || !completionTarget) { present(); return; }
        completionTarget->c->completion(completionTarget->path, completionTarget->line, completionTarget->col, 1, [this, options, present, wanted](std::vector<LspCompletion> items) {
            for (const auto& it : items) {
                if (it.filterText != wanted || it.include.empty()) continue;
                const std::string header = it.include, title = "Add #include " + header;
                if (std::ranges::any_of(*options, [&](const FixOption& o) { return o.title == title; })) continue;
                options->push_back({title, [this, header] { if (!docs_.empty()) addDependency(doc(), header, ""); }});
            }
            present();
        });
    });
}

std::set<int> App::unusedLines(const Document& d) {
    std::set<int> out;
    if (!cfgB("editor.greyUnused") || !isCppDoc(d)) return out;
    if (auto it = unusedIncludes_.find(d.path); it != unusedIncludes_.end())
        for (const auto& g : it->second)   // only while that line still is the include the server meant
            if (g.line < d.buf.lineCount() && d.buf.line(g.line).find("include") != std::string::npos) out.insert(g.line);
    UnusedLines& u = unusedImports_[&d];
    if (u.version != d.buf.version() || u.scan != moduleInfoStamp_) {
        u.version = d.buf.version();
        u.scan = moduleInfoStamp_;
        u.imports.clear();
        const std::string text = d.buf.text();
        // while the module index is empty (not read yet) only `import std;` can be judged
        if (imports::usesModules(text))
            for (int l : imports::unusedImports(text, moduleInfos_)) u.imports.insert(l);
    }
    out.insert(u.imports.begin(), u.imports.end());
    return out;
}

void App::organizeImports() {
    if (docs_.empty()) return;
    Document& d = doc();
    if (!isCppDoc(d)) return;
    std::vector<int> unused;   // includes the server reports; unused imports are only greyed (the guess is not safe enough to delete)
    if (auto it = unusedIncludes_.find(d.path); it != unusedIncludes_.end())
        for (const auto& g : it->second)
            if (g.line < d.buf.lineCount() && d.buf.line(g.line).find("include") != std::string::npos) unused.push_back(g.line);
    const std::string before = d.buf.text();
    std::string after = imports::organize(before, unused);
    if (after == before) { setMessage("Includes and imports are already in order", false, 2); return; }
    const Pos cursor = d.cursor;
    const int removed = static_cast<int>(std::ranges::count(before, '\n') - std::ranges::count(after, '\n'));
    d.buf.breakGroup();
    d.buf.replace({0, 0}, d.buf.end(), after, {d.cursor, d.anchor});
    d.buf.breakGroup();
    d.cursor = d.anchor = d.buf.clamp({cursor.line - removed, cursor.col});
    setMessage(removed > 0 ? std::format("Organized imports ({} line{} removed)", removed, removed == 1 ? "" : "s") : "Organized imports", false, 2.5f);
    dirty_ = true;
}

}  // namespace ide
