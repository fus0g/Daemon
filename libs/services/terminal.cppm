// SPDX-License-Identifier: MIT
// daemon.services.terminal — the terminal emulator lives in darksister (darksister.terminal); this module keeps Daemon's names.
export module daemon.services.terminal;
export import darksister.terminal;

export namespace ide {
using darksister::Terminal;
using darksister::TermCell;
using darksister::pasteText;
using darksister::WheelLines;
}  // namespace ide
