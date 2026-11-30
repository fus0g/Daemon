// SPDX-License-Identifier: GPL-3.0-or-later
// daemon.services.imports - the text side of automatic includes / imports: which names a module exports, where a new
// `#include` or `import` goes so the block stays sorted, and tidying (sorting, removing duplicates) the existing ones.
export module daemon.services.imports;
import std;

export namespace ide::imports {

struct Symbol {
    std::string name;
    std::string ns;          // "ide::json", empty at global scope
    std::string module;      // the module that exports it
    int kind = 0;            // LSP CompletionItemKind: 3 function, 6 variable, 7 class, 13 enum, 22 struct, 25 type alias
};

// The namespace-scope names `source` exports (export declarations, `export { }` and `export namespace` blocks). Members of
// classes are not listed: they come with their class.
std::vector<Symbol> exportedSymbols(std::string_view source, const std::string& module);

// What a module offers, as far as its text tells: used to decide whether an `import` of it is needed anywhere.
struct ModuleInfo {
    std::vector<std::string> names;       // exported names
    std::vector<std::string> reexports;   // `export import x;` (":part" completed to the full name)
    bool opaque = false;                  // exports things that are used without being named (operators, specializations,
                                          // using-directives) or nothing recognisable: never call an import of it unused
};
ModuleInfo moduleInfo(std::string_view source, const std::string& name);

// 0-based lines of `import` statements that nothing in `source` uses. Only imports of modules that are in `known` (or `std`)
// can be reported; anything uncertain counts as used.
std::vector<int> unusedImports(std::string_view source, const std::map<std::string, ModuleInfo>& known);

struct Insertion {
    int line = 0;            // insert before this line
    std::string text;        // one or more complete lines, ending in '\n'
};

// Where `import name;` goes; nothing when the file imports it already (or is that module).
std::optional<Insertion> addImport(std::string_view source, const std::string& name);
// Where `#include header` goes (`header` with its <> or ""); nothing when it is there already.
std::optional<Insertion> addInclude(std::string_view source, const std::string& header);

// True for a file that is a module unit or imports something.
bool usesModules(std::string_view source);
// The modules a file imports, and the module it belongs to ("" if none).
std::vector<std::string> importsOf(std::string_view source);
std::string moduleOf(std::string_view source);
// A C++ standard library header (<vector>, <cstdio>, ...), which `import std;` replaces in a module unit.
bool isStandardHeader(const std::string& header);

// Sorts each block of consecutive #include lines and of import lines and drops duplicates; `unused` are 0-based line numbers of
// includes to remove (the language server says they are not used). Returns the new text (unchanged when nothing to do).
std::string organize(std::string_view source, const std::vector<int>& unused = {});

}  // namespace ide::imports
