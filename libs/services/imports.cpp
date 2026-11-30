// SPDX-License-Identifier: GPL-3.0-or-later
module daemon.services.imports;
import std;

namespace ide::imports {

namespace {

bool identChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

std::vector<std::string> splitLines(std::string_view s) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i <= s.size()) {
        const auto e = s.find('\n', i);
        if (e == std::string_view::npos) { if (i < s.size()) out.emplace_back(s.substr(i)); break; }
        out.emplace_back(s.substr(i, e - i));
        i = e + 1;
    }
    for (auto& l : out) if (!l.empty() && l.back() == '\r') l.pop_back();
    return out;
}

std::string_view trim(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r')) s.remove_suffix(1);
    return s;
}

bool eatWord(std::string_view& s, std::string_view w) {
    if (!s.starts_with(w) || (s.size() > w.size() && identChar(s[w.size()]))) return false;
    s.remove_prefix(w.size());
    s = trim(s);
    return true;
}

// "import x.y;" / "export import :part;" -> the name; "" when the line is not an import
std::string importName(std::string_view line) {
    std::string_view s = trim(line);
    eatWord(s, "export");
    if (!eatWord(s, "import")) return {};
    const auto semi = s.find(';');
    if (semi == std::string_view::npos) return {};
    return std::string(trim(s.substr(0, semi)));
}

// "#include <a>" -> "<a>"
std::string includeName(std::string_view line) {
    std::string_view s = trim(line);
    if (!s.starts_with('#')) return {};
    s.remove_prefix(1);
    s = trim(s);
    if (!eatWord(s, "include")) return {};
    if (s.empty()) return {};
    const char close = s.front() == '<' ? '>' : s.front() == '"' ? '"' : 0;
    if (!close) return {};
    const auto e = s.find(close, 1);
    return e == std::string_view::npos ? std::string() : std::string(s.substr(0, e + 1));
}

// "export module a.b;" / "module a;" -> {name, isModuleLine}; "module;" has an empty name
std::pair<std::string, bool> moduleLine(std::string_view line) {
    std::string_view s = trim(line);
    eatWord(s, "export");
    if (!eatWord(s, "module")) return {"", false};
    const auto semi = s.find(';');
    if (semi == std::string_view::npos) return {"", false};
    return {std::string(trim(s.substr(0, semi))), true};
}

std::string importKey(const std::string& n) {   // std first, then partitions of this module, then alphabetically
    if (n == "std") return "0";
    if (n == "std.compat") return "1";
    if (n.starts_with(':')) return "2" + n;
    return "3" + n;
}

std::string includeKey(const std::string& h) {   // "local.h" before <system> within one block; then by name, ignoring case
    std::string k = h.starts_with('"') ? "0" : "1";
    for (char c : h.substr(1)) k += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return k;
}

// The line after the leading comment block / #pragma once / include guard.
int afterPreamble(const std::vector<std::string>& lines) {
    std::size_t i = 0;
    bool block = false;
    int guardDefine = -1;
    for (; i < lines.size(); ++i) {
        std::string_view s = trim(lines[i]);
        if (block) { if (s.find("*/") != std::string_view::npos) block = false; continue; }
        if (s.starts_with("//") || s.empty()) continue;
        if (s.starts_with("/*")) { if (s.find("*/") == std::string_view::npos) block = true; continue; }
        if (s.starts_with("#pragma once")) continue;
        if (s.starts_with("#ifndef") && i + 1 < lines.size() && trim(lines[i + 1]).starts_with("#define")) { guardDefine = static_cast<int>(i) + 1; i += 1; continue; }
        break;
    }
    (void)guardDefine;
    return static_cast<int>(i);
}

// The comments / blank lines right above `line` stay with what follows them: insert in front of them.
int beforeComments(const std::vector<std::string>& lines, int line) {
    while (line > 0 && trim(lines[static_cast<std::size_t>(line - 1)]).empty()) --line;
    return line;
}

}  // namespace

bool usesModules(std::string_view source) {
    for (const auto& l : splitLines(source))
        if (!importName(l).empty() || (moduleLine(l).second)) return true;
    return false;
}

std::vector<std::string> importsOf(std::string_view source) {
    std::vector<std::string> out;
    for (const auto& l : splitLines(source))
        if (auto n = importName(l); !n.empty()) out.push_back(n);
    return out;
}

std::string moduleOf(std::string_view source) {
    for (const auto& l : splitLines(source))
        if (auto [n, is] = moduleLine(l); is && !n.empty()) return n;
    return {};
}

bool isStandardHeader(const std::string& header) {
    static const std::set<std::string> std_ = {
        "algorithm", "any", "array", "atomic", "barrier", "bit", "bitset", "charconv", "chrono", "codecvt", "compare", "complex", "concepts", "condition_variable",
        "coroutine", "cstddef", "cstdint", "cstdio", "cstdlib", "cstring", "ctime", "cwchar", "cwctype", "cctype", "cerrno", "cfenv", "cfloat", "cinttypes",
        "climits", "clocale", "cmath", "csetjmp", "csignal", "cstdarg", "cuchar", "cassert", "deque", "exception", "execution", "expected", "filesystem",
        "flat_map", "flat_set", "format", "forward_list", "fstream", "functional", "future", "generator", "initializer_list", "iomanip", "ios", "iosfwd",
        "iostream", "istream", "iterator", "latch", "limits", "list", "locale", "map", "mdspan", "memory", "memory_resource", "mutex", "new", "numbers",
        "numeric", "optional", "ostream", "print", "queue", "random", "ranges", "ratio", "regex", "scoped_allocator", "semaphore", "set", "shared_mutex",
        "source_location", "span", "spanstream", "sstream", "stack", "stacktrace", "stdexcept", "stdfloat", "stop_token", "streambuf", "string", "string_view",
        "syncstream", "system_error", "thread", "tuple", "type_traits", "typeindex", "typeinfo", "unordered_map", "unordered_set", "utility", "valarray", "variant",
        "vector", "version",
    };
    if (header.size() < 3 || header.front() != '<' || header.back() != '>') return false;
    return std_.contains(header.substr(1, header.size() - 2));
}

std::optional<Insertion> addImport(std::string_view source, const std::string& name) {
    const auto lines = splitLines(source);
    std::string own;
    for (const auto& l : lines) if (auto [n, is] = moduleLine(l); is && !n.empty()) { own = n; break; }
    if (own == name) return std::nullopt;
    int first = -1, last = -1, before = -1;
    for (int i = 0; i < static_cast<int>(lines.size()); ++i) {
        const std::string n = importName(lines[static_cast<std::size_t>(i)]);
        if (n.empty()) continue;
        if (n == name) return std::nullopt;
        if (first < 0) first = i;
        last = i;
        if (before < 0 && importKey(name) < importKey(n)) before = i;
    }
    const std::string text = "import " + name + ";\n";
    if (first >= 0) return Insertion{before >= 0 ? before : last + 1, text};
    // no imports yet: after the module declaration
    for (int i = 0; i < static_cast<int>(lines.size()); ++i)
        if (auto [n, is] = moduleLine(lines[static_cast<std::size_t>(i)]); is && !n.empty()) return Insertion{i + 1, text};
    // an ordinary file: after the includes, else after the leading comments
    int lastInclude = -1;
    for (int i = 0; i < static_cast<int>(lines.size()); ++i) if (!includeName(lines[static_cast<std::size_t>(i)]).empty()) lastInclude = i;
    if (lastInclude >= 0) return Insertion{lastInclude + 1, text};
    const int at = afterPreamble(lines);
    return Insertion{at, text + (at < static_cast<int>(lines.size()) && !trim(lines[static_cast<std::size_t>(at)]).empty() ? "\n" : "")};
}

std::optional<Insertion> addInclude(std::string_view source, const std::string& header) {
    const auto lines = splitLines(source);
    const std::string text = "#include " + header + "\n";
    // include blocks: runs of consecutive #include lines
    struct Block { int first, last; bool quoted, angled; };
    std::vector<Block> blocks;
    int depth = 0;
    for (int i = 0; i < static_cast<int>(lines.size()); ++i) {
        std::string_view s = trim(lines[static_cast<std::size_t>(i)]);
        if (s.starts_with("#if")) ++depth;
        else if (s.starts_with("#endif")) --depth;
        const std::string h = includeName(s);
        if (h.empty()) continue;
        if (h == header) return std::nullopt;
        if (depth > (trim(lines[0]).starts_with("#ifndef") ? 1 : 0)) continue;   // not into a conditional section
        if (blocks.empty() || blocks.back().last != i - 1) blocks.push_back({i, i, false, false});
        blocks.back().last = i;
        (h.front() == '"' ? blocks.back().quoted : blocks.back().angled) = true;
    }
    if (!blocks.empty()) {
        const bool angled = header.front() == '<';
        const Block* b = nullptr;
        for (const auto& x : blocks) if (angled ? x.angled : x.quoted) { b = &x; break; }
        if (!b) b = &blocks.back();
        for (int i = b->first; i <= b->last; ++i) {
            const std::string h = includeName(lines[static_cast<std::size_t>(i)]);
            if (includeKey(header) < includeKey(h)) return Insertion{i, text};
        }
        return Insertion{b->last + 1, text};
    }
    // no include yet: after `module;`, or after the leading comments, before anything else
    for (int i = 0; i < static_cast<int>(lines.size()); ++i)
        if (auto [n, is] = moduleLine(lines[static_cast<std::size_t>(i)]); is && n.empty()) return Insertion{i + 1, text};
    int at = afterPreamble(lines);
    for (int i = 0; i < static_cast<int>(lines.size()); ++i)
        if (auto [n, is] = moduleLine(lines[static_cast<std::size_t>(i)]); is && !n.empty()) {   // a module unit: the global module fragment comes first
            return Insertion{beforeComments(lines, i), "module;\n" + text};
        }
    return Insertion{at, text + (at < static_cast<int>(lines.size()) && !trim(lines[static_cast<std::size_t>(at)]).empty() ? "\n" : "")};
}

std::string organize(std::string_view source, const std::vector<int>& unused) {
    auto lines = splitLines(source);
    const std::set<int> drop(unused.begin(), unused.end());
    std::vector<std::string> out;
    std::set<std::string> seenIncludes, seenImports;
    for (std::size_t i = 0; i < lines.size();) {
        const bool inc = !includeName(lines[i]).empty(), imp = !importName(lines[i]).empty();
        if (!inc && !imp) {
            const std::string_view s = trim(lines[i]);
            if (s.starts_with("#if") || s.starts_with("#else") || s.starts_with("#elif") || s.starts_with("#endif")) seenIncludes.clear();   // other branch
            out.push_back(lines[i]);
            ++i;
            continue;
        }
        std::vector<std::pair<std::string, std::string>> block;   // sort key, line
        std::size_t j = i;
        for (; j < lines.size(); ++j) {
            const std::string h = includeName(lines[j]), n = importName(lines[j]);
            if (inc ? h.empty() : n.empty()) break;
            if (inc) {
                if (drop.contains(static_cast<int>(j)) || !seenIncludes.insert(h).second) continue;
                block.emplace_back(includeKey(h), lines[j]);
            } else {
                if (!seenImports.insert(n).second) continue;
                block.emplace_back(importKey(n), lines[j]);
            }
        }
        std::ranges::stable_sort(block, {}, &std::pair<std::string, std::string>::first);
        for (auto& [k, l] : block) out.push_back(std::move(l));
        i = j;
    }
    std::string text;
    for (std::size_t k = 0; k < out.size(); ++k) { text += out[k]; if (k + 1 < out.size()) text += '\n'; }
    if (!source.empty() && source.back() == '\n') text += '\n';
    return text;
}

// ---------------------------------------------------------------------------------------------- exported names

namespace {

struct Tok { std::string s; bool ident = false; };

// Comments, strings and preprocessor lines removed; `::` kept as one token.
std::vector<Tok> tokens(std::string_view t) {
    std::vector<Tok> out;
    bool lineStart = true;
    for (std::size_t i = 0; i < t.size();) {
        const char c = t[i];
        if (c == '\n') { lineStart = true; ++i; continue; }
        if (c == ' ' || c == '\t' || c == '\r') { ++i; continue; }
        if (c == '/' && i + 1 < t.size() && t[i + 1] == '/') { while (i < t.size() && t[i] != '\n') ++i; continue; }
        if (c == '/' && i + 1 < t.size() && t[i + 1] == '*') { const auto e = t.find("*/", i + 2); i = e == std::string_view::npos ? t.size() : e + 2; continue; }
        if (c == '#' && lineStart) {   // a preprocessor line (with continuations)
            while (i < t.size() && !(t[i] == '\n' && t[i - 1] != '\\')) ++i;
            continue;
        }
        lineStart = false;
        if (c == 'R' && i + 1 < t.size() && t[i + 1] == '"') {   // raw string
            const auto open = t.find('(', i + 2);
            if (open != std::string_view::npos) {
                const std::string close = ")" + std::string(t.substr(i + 2, open - i - 2)) + "\"";
                const auto e = t.find(close, open);
                i = e == std::string_view::npos ? t.size() : e + close.size();
                out.push_back({"\"\"", false});
                continue;
            }
        }
        if (c == '"' || c == '\'') {
            if (c == '\'' && i > 0 && identChar(t[i - 1])) { ++i; continue; }   // digit separator
            std::size_t j = i + 1;
            while (j < t.size() && t[j] != c && t[j] != '\n') { if (t[j] == '\\') ++j; ++j; }
            i = std::min(t.size(), j + 1);
            out.push_back({"\"\"", false});
            continue;
        }
        if (identChar(c)) {
            std::size_t j = i;
            while (j < t.size() && identChar(t[j])) ++j;
            out.push_back({std::string(t.substr(i, j - i)), !std::isdigit(static_cast<unsigned char>(c))});
            i = j;
            continue;
        }
        if (c == ':' && i + 1 < t.size() && t[i + 1] == ':') { out.push_back({"::", false}); i += 2; continue; }
        out.push_back({std::string(1, c), false});
        ++i;
    }
    return out;
}

struct Scanner {
    const std::vector<Tok>& T;
    const std::string& module;
    std::vector<Symbol> out;

    std::size_t n() const { return T.size(); }
    bool is(std::size_t i, std::string_view s) const { return i < n() && T[i].s == s; }
    std::size_t matching(std::size_t i, std::string_view open, std::string_view close) const {
        int d = 0;
        for (; i < n(); ++i) {
            if (T[i].s == open) ++d;
            else if (T[i].s == close && --d == 0) return i;
        }
        return n();
    }
    std::size_t skipAngles(std::size_t i) const {   // from '<' past its '>'
        int d = 0;
        for (; i < n(); ++i) {
            if (T[i].s == "<") ++d;
            else if (T[i].s == ">") { if (--d == 0) return i + 1; }
            else if (T[i].s == "(") i = matching(i, "(", ")");
        }
        return n();
    }
    void add(const std::string& name, const std::string& ns, int kind) {
        for (const auto& s : out) if (s.name == name && s.ns == ns) return;   // overloads: once
        out.push_back({name, ns, module, kind});
    }

    // Declarations from i up to the matching '}' (or the end). `exported`: everything here is exported.
    std::size_t scope(std::size_t i, const std::string& ns, bool exported) {
        while (i < n()) {
            if (is(i, "}")) return i + 1;
            if (is(i, ";")) { ++i; continue; }
            bool ex = exported;
            if (is(i, "export")) {
                ex = true;
                ++i;
                if (is(i, "module") || is(i, "import")) { while (i < n() && !is(i, ";")) ++i; continue; }
                if (is(i, "{")) { i = scope(i + 1, ns, true); continue; }
            } else if (is(i, "module") || is(i, "import")) { while (i < n() && !is(i, ";")) ++i; continue; }
            i = declaration(i, ns, ex);
        }
        return i;
    }

    std::size_t declaration(std::size_t i, const std::string& ns, bool ex) {
        if (is(i, "inline") && is(i + 1, "namespace")) ++i;
        if (is(i, "namespace")) {
            std::size_t j = i + 1;
            std::string name;
            while (j < n() && (T[j].ident || is(j, "::"))) { name += T[j].s; ++j; }
            if (is(j, "=")) { while (j < n() && !is(j, ";")) ++j; return j + 1; }   // namespace alias
            if (is(j, "{")) {
                const std::string inner = name.empty() ? ns : (ns.empty() ? name : ns + "::" + name);
                return scope(j + 1, inner, ex && !name.empty());   // an unnamed namespace has internal linkage
            }
            return j + 1;
        }
        // template headers and attributes
        while (i < n()) {
            if (is(i, "template")) { ++i; if (is(i, "<")) i = skipAngles(i); continue; }
            if (is(i, "[") && is(i + 1, "[")) { i = matching(i, "[", "]") + 1; continue; }
            if (is(i, "requires")) { ++i; if (is(i, "(")) i = matching(i, "(", ")") + 1; else while (i < n() && (T[i].ident || is(i, "::"))) { ++i; if (is(i, "<")) i = skipAngles(i); } continue; }
            if (is(i, "extern") && i + 1 < n() && T[i + 1].s == "\"\"") { i += 2; if (is(i, "{")) return scope(i + 1, ns, ex); continue; }
            break;
        }
        if (is(i, "concept")) {
            if (ex && i + 1 < n() && T[i + 1].ident) add(T[i + 1].s, ns, 8);
            return statementEnd(i);
        }
        if (is(i, "using")) {
            if (ex && i + 1 < n() && T[i + 1].ident && is(i + 2, "=")) add(T[i + 1].s, ns, 25);
            else if (ex && !is(i + 1, "namespace")) {   // `using a::b::name;` re-exports name
                std::size_t j = i + 1;
                std::string last;
                while (j < n() && (T[j].ident || is(j, "::"))) { if (T[j].ident) last = T[j].s; ++j; }
                if (is(j, ";") && !last.empty()) add(last, ns, 6);
            }
            return statementEnd(i);
        }
        if (is(i, "typedef")) {
            const std::size_t end = statementEnd(i);
            if (ex && end >= 2 && T[end - 2].ident) add(T[end - 2].s, ns, 25);
            return end;
        }
        if (is(i, "class") || is(i, "struct") || is(i, "union") || is(i, "enum")) {
            const bool isEnum = is(i, "enum"), isStruct = is(i, "struct");
            std::size_t j = i + 1;
            if (isEnum && (is(j, "class") || is(j, "struct"))) ++j;
            while (is(j, "[") && is(j + 1, "[")) j = matching(j, "[", "]") + 1;
            if (j < n() && T[j].ident) {
                std::size_t k = j + 1;
                if (is(k, "<")) return statementEnd(i);   // a specialization: the primary template is listed
                if (is(k, "final")) ++k;
                if (is(k, "{") || is(k, ":") || is(k, ";")) {   // a definition or forward declaration (not `struct X f();`)
                    if (ex && !is(k, ";")) add(T[j].s, ns, isEnum ? 13 : isStruct ? 22 : 7);
                    return statementEnd(i);
                }
            }
            if (!(j < n() && T[j].ident)) return statementEnd(i);
            i = j;   // `struct X f(...)`: treat as an ordinary declaration
        }
        // a function or variable: the name is the identifier before the first '(', '=', '{', '[' or ';' outside <>
        std::size_t j = i;
        std::string name;
        bool qualified = false, op = false;
        while (j < n()) {
            const std::string& s = T[j].s;
            if (s == "operator") { op = true; break; }
            if (s == "<") { j = skipAngles(j); continue; }
            if (s == "decltype" || s == "alignas" || s == "noexcept") { if (is(j + 1, "(")) j = matching(j + 1, "(", ")") + 1; else ++j; continue; }
            if (s == "(" || s == "=" || s == "{" || s == ";" || s == "[") break;
            if (s == "::") qualified = true;
            else if (T[j].ident) { name = s; qualified = j > i && T[j - 1].s == "::"; }
            ++j;
        }
        const bool function = is(j, "(");
        if (ex && !op && !qualified && !name.empty() && name != "static_assert") add(name, ns, function ? 3 : 6);
        return statementEnd(j);
    }

    // Past the ';' or the closing brace of a body that ends the declaration starting before i.
    std::size_t statementEnd(std::size_t i) const {
        while (i < n()) {
            if (is(i, ";")) return i + 1;
            if (is(i, "(")) { i = matching(i, "(", ")") + 1; continue; }
            if (is(i, "{")) {
                const std::size_t close = matching(i, "{", "}");
                // a function body ends the declaration; a class body or braced initialiser is followed by ';' (or declarators)
                std::size_t k = close + 1;
                if (is(k, ";")) return k + 1;
                return k;
            }
            if (is(i, "}")) return i;
            ++i;
        }
        return i;
    }
};

}  // namespace

std::vector<Symbol> exportedSymbols(std::string_view source, const std::string& module) {
    const auto T = tokens(source);
    Scanner s{T, module, {}};
    std::size_t i = 0;
    while (i < T.size()) i = std::max(s.scope(i, "", false), i + 1);
    return s.out;
}

ModuleInfo moduleInfo(std::string_view source, const std::string& name) {
    ModuleInfo info;
    for (const auto& s : exportedSymbols(source, name)) info.names.push_back(s.name);
    for (const auto& l : splitLines(source)) {
        std::string_view t = trim(l);
        if (!eatWord(t, "export") || !t.starts_with("import")) continue;
        std::string n = importName(l);
        if (n.empty()) continue;
        if (n.starts_with(':')) n = name.substr(0, name.find(':')) + n;
        info.reexports.push_back(n);
    }
    const auto T = tokens(source);
    for (std::size_t i = 0; i + 1 < T.size(); ++i) {
        if (T[i].s == "operator") info.opaque = true;
        if (T[i].s == "template" && T[i + 1].s == "<" && i + 2 < T.size() && T[i + 2].s == ">") info.opaque = true;   // template<> specialization
        if (T[i].s == "export" && (T[i + 1].s == "using") && i + 2 < T.size() && T[i + 2].s == "namespace") info.opaque = true;
    }
    if (info.names.empty() && info.reexports.empty()) info.opaque = true;
    return info;
}

std::vector<int> unusedImports(std::string_view source, const std::map<std::string, ModuleInfo>& known) {
    const auto lines = splitLines(source);
    // identifiers of everything but the import / module statements themselves
    std::string body;
    for (const auto& l : lines) {
        if (importName(l).empty() && !moduleLine(l).second) body += l;
        body += '\n';
    }
    std::unordered_set<std::string> used;
    for (const auto& t : tokens(body)) if (t.ident) used.insert(t.s);
    std::string own;
    for (const auto& l : lines) if (auto [n, is] = moduleLine(l); is && !n.empty()) { own = n; break; }

    std::vector<int> out;
    for (int i = 0; i < static_cast<int>(lines.size()); ++i) {
        std::string_view t = trim(lines[static_cast<std::size_t>(i)]);
        if (t.starts_with("export")) continue;   // a re-export is there for the importers
        std::string name = importName(lines[static_cast<std::size_t>(i)]);
        if (name.empty() || name.front() == '"' || name.front() == '<') continue;
        if (name == "std") { if (!used.contains("std")) out.push_back(i); continue; }
        if (name.starts_with(':')) {
            if (own.empty()) continue;
            name = own.substr(0, own.find(':')) + name;
        }
        // is any name of the module, or of what it re-exports, mentioned?
        std::vector<std::string> todo = {name};
        std::set<std::string> seen;
        bool needed = false;
        while (!todo.empty() && !needed) {
            const std::string m = todo.back();
            todo.pop_back();
            if (!seen.insert(m).second) continue;
            if (m == "std") { needed = used.contains("std"); continue; }
            const auto it = known.find(m);
            if (it == known.end() || it->second.opaque) { needed = true; break; }
            for (const auto& n : it->second.names) if (used.contains(n)) { needed = true; break; }
            todo.insert(todo.end(), it->second.reexports.begin(), it->second.reexports.end());
        }
        if (!needed) out.push_back(i);
    }
    return out;
}

}  // namespace ide::imports
