// SPDX-License-Identifier: MIT
// daemon.text.document — the editable document lives in darksister (darksister.textdocument); Daemon's Document adds the
// language-server state it keeps per file.
export module daemon.text.document;
import std;
export import darksister.textdocument;

export namespace ide {
using darksister::CharClass;
using darksister::classify;
using darksister::findAll;
using darksister::matchStarts;

class Document : public darksister::TextDocument {
public:
    // Language-server sync state (managed by the app).
    int lspVersion = 0;
    std::uint64_t lspSent = 0;  // buffer version last sent to the server
    bool lspOpen = false;
};
}  // namespace ide
