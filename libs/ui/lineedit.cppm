// SPDX-License-Identifier: GPL-3.0-or-later
// daemon.ui.lineedit - the model of a one-line text field: caret, selection, word moves, clipboard and undo. Every input box of
// the IDE (dialogs, the sidebar cards, find / replace, search, commit message, debug console) edits through this.
export module daemon.ui.lineedit;
import std;
import daemon.base.util;
import daemon.ui.input;

export namespace ide {

struct LineEdit {
    std::string text;
    std::size_t cur = 0;
    std::size_t anchor = std::string::npos;   // the other end of the selection (npos: none)

    struct Snapshot { std::string text; std::size_t cur = 0; };
    std::vector<Snapshot> undoStack, redoStack;
    bool typing = false;                      // consecutive typed characters undo together

    bool hasSelection() const { return anchor != std::string::npos && std::min(anchor, text.size()) != std::min(cur, text.size()); }
    std::pair<std::size_t, std::size_t> selection() const {
        const std::size_t c = std::min(cur, text.size()), a = anchor == std::string::npos ? c : std::min(anchor, text.size());
        return {std::min(a, c), std::max(a, c)};
    }
    std::string selected() const { const auto [a, b] = selection(); return text.substr(a, b - a); }

    // Replaces the content (a new value from the program: no selection, no undo into the old one).
    void set(std::string value) { text = std::move(value); cur = text.size(); anchor = std::string::npos; undoStack.clear(); redoStack.clear(); typing = false; }
    void select(std::size_t from, std::size_t to) { anchor = std::min(from, text.size()); cur = std::min(to, text.size()); typing = false; }
    void selectAll() { select(0, text.size()); }
    void place(std::size_t pos, bool extend = false) {
        if (!extend) anchor = std::string::npos;
        else if (anchor == std::string::npos) anchor = std::min(cur, text.size());
        cur = std::min(pos, text.size());
        typing = false;
    }
    void selectWordAt(std::size_t pos) {
        if (text.empty()) return;
        std::size_t p = std::min(pos, text.size() - 1);
        const int k = kind(text[p]);
        std::size_t a = p, b = p;
        while (a > 0 && kind(text[a - 1]) == k) --a;
        while (b < text.size() && kind(text[b]) == k) ++b;
        select(a, b);
    }
    // Types `s` over the selection.
    void insert(std::string_view s) {
        remember(s.size() <= 4 && !hasSelection());
        eraseSelection();
        cur = std::min(cur, text.size());
        text.insert(cur, s);
        cur += s.size();
    }

    // Would key() act on this? Owners use it to let every other shortcut through.
    static bool wants(const KeyEvent& k) {
        if (k.alt || k.super) return false;
        switch (k.key) {
            case Key::Left: case Key::Right: case Key::Home: case Key::End: case Key::Backspace: case Key::Delete: return true;
            case Key::Insert: return k.ctrl || k.shift;
            case Key::Char:
                if (k.ctrl) return k.ch == 'a' || k.ch == 'c' || k.ch == 'x' || k.ch == 'v' || k.ch == 'z' || k.ch == 'y';
                return !k.text.empty();
            default: return false;
        }
    }

    // Handles an editing key; false when it was not one (or Ctrl+C / Ctrl+X had nothing selected, so someone else may copy).
    bool key(const KeyEvent& k, const std::function<std::string()>& paste, const std::function<void(const std::string&)>& copy) {
        cur = std::min(cur, text.size());
        if (anchor != std::string::npos) anchor = std::min(anchor, text.size());
        if (!wants(k)) return false;
        auto doCopy = [&] { if (!hasSelection()) return false; copy(selected()); return true; };
        auto doCut = [&] { if (!doCopy()) return false; remember(false); eraseSelection(); return true; };
        auto doPaste = [&] {
            std::string c = paste();
            std::erase(c, '\r');
            if (const auto nl = c.find('\n'); nl != std::string::npos) c.resize(nl);   // one line
            if (!c.empty()) { remember(false); eraseSelection(); text.insert(cur, c); cur += c.size(); }
            return true;
        };
        switch (k.key) {
            case Key::Left:
                if (!k.shift && hasSelection() && !k.ctrl) place(selection().first);
                else place(k.ctrl ? wordLeft(cur) : (cur > 0 ? utf8Prev(text, cur) : 0), k.shift);
                return true;
            case Key::Right:
                if (!k.shift && hasSelection() && !k.ctrl) place(selection().second);
                else place(k.ctrl ? wordRight(cur) : (cur < text.size() ? utf8Next(text, cur) : cur), k.shift);
                return true;
            case Key::Home: place(0, k.shift); return true;
            case Key::End: place(text.size(), k.shift); return true;
            case Key::Backspace: case Key::Delete: {
                if (k.key == Key::Delete && k.shift) { doCut(); return true; }
                if (!hasSelection()) {
                    const bool back = k.key == Key::Backspace;
                    const std::size_t to = back ? (k.ctrl ? wordLeft(cur) : (cur > 0 ? utf8Prev(text, cur) : 0))
                                                : (k.ctrl ? wordRight(cur) : (cur < text.size() ? utf8Next(text, cur) : cur));
                    if (to == cur) return true;
                    anchor = to;
                }
                remember(false);
                eraseSelection();
                return true;
            }
            case Key::Insert: if (k.ctrl) { doCopy(); return true; } return doPaste();
            case Key::Char:
                if (!k.ctrl) { const bool run = typing && !hasSelection(); if (!run) remember(false); eraseSelection(); text.insert(cur, k.text); cur += k.text.size(); typing = true; return true; }
                switch (k.ch) {
                    case 'a': selectAll(); return true;
                    case 'c': return doCopy();
                    case 'x': return doCut();
                    case 'v': return doPaste();
                    case 'z': if (!k.shift) { step(undoStack, redoStack); return true; } step(redoStack, undoStack); return true;
                    case 'y': step(redoStack, undoStack); return true;
                    default: return false;
                }
            default: return false;
        }
    }

private:
    static int kind(char c) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (u == ' ' || u == '\t') return 0;
        return std::isalnum(u) || u == '_' || u >= 0x80 ? 1 : 2;
    }
    std::size_t wordLeft(std::size_t p) const {
        while (p > 0 && kind(text[p - 1]) == 0) --p;
        if (p == 0) return 0;
        const int k = kind(text[p - 1]);
        while (p > 0 && kind(text[p - 1]) == k) --p;
        return p;
    }
    std::size_t wordRight(std::size_t p) const {
        if (p >= text.size()) return text.size();
        const int k = kind(text[p]);
        while (p < text.size() && kind(text[p]) == k) ++p;
        while (p < text.size() && kind(text[p]) == 0) ++p;
        return p;
    }
    void eraseSelection() {
        if (!hasSelection()) { anchor = std::string::npos; return; }
        const auto [a, b] = selection();
        text.erase(a, b - a);
        cur = a;
        anchor = std::string::npos;
    }
    void remember(bool continuesTyping) {
        if (!continuesTyping || !typing) {
            undoStack.push_back({text, cur});
            if (undoStack.size() > 100) undoStack.erase(undoStack.begin());
        }
        redoStack.clear();
        typing = continuesTyping;
    }
    void step(std::vector<Snapshot>& from, std::vector<Snapshot>& to) {
        if (from.empty()) return;
        to.push_back({text, cur});
        text = std::move(from.back().text);
        cur = from.back().cur;
        from.pop_back();
        anchor = std::string::npos;
        typing = false;
    }
};

}  // namespace ide
