// SPDX-License-Identifier: MIT
// daemon.text.buffer — the text buffer lives in darksister (darksister.textbuffer); this module keeps Daemon's names.
export module daemon.text.buffer;
export import darksister.textbuffer;

export namespace ide {
using darksister::Pos;
using darksister::Selection;
using darksister::endOf;
using Buffer = darksister::TextBuffer;
}  // namespace ide
