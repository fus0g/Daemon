// SPDX-License-Identifier: GPL-3.0-or-later
// daemon.util — UTF-8 helpers, file I/O and a tiny PNG writer (used for --screenshot).
export module daemon.base.util;
import std;
export import darksister.util;   // the UTF-8, file-reading and PNG helpers live in the UI framework, which must not import the application

export namespace ide {

// darksister's helpers, under the names the rest of Daemon has always used.
using darksister::kReplacementChar;
using darksister::decodeUtf8;
using darksister::appendUtf8;
using darksister::utf8Next;
using darksister::utf8Prev;
using darksister::utf8Length;
using darksister::readFile;
using darksister::crc32;
using darksister::writePng;
using darksister::setLogSink;
using darksister::logMessage;

// ---------------------------------------------------------------- UTF-8 (decodeUtf8, appendUtf8, utf8Next/Prev: darksister.util)

// Display column (in cells) of byte offset `byteCol`, expanding tabs.
int displayCol(std::string_view line, int byteCol, int tabWidth);

// Byte offset whose display column is closest to `dcol` (snapping to a boundary).
int byteColAt(std::string_view line, int dcol, int tabWidth);

// ---------------------------------------------------------------- Files

bool writeFile(const std::filesystem::path& p, std::string_view data);
// `s` as one quoted argument of a .desktop file's Exec= line: inside quotes " ` $ and \ need a backslash (the Desktop Entry spec),
// and the backslash itself is an escape of the file format, so each of those characters is written with two. Control characters
// (a line break would start a new key) are dropped.
std::string desktopExecArg(std::string_view s);
// True when `text` is a launcher entry that Daemon wrote itself (app/impl/desktop.cpp), as opposed to one a user made or a package installed.
bool isDaemonLauncherEntry(std::string_view text);
// For the user's own files: writes a temporary file next to the target, flushes it to disk and renames it over the target, so a
// full disk, a crash or a kill never leaves the file empty or half written. Keeps the permissions and writes through a symlink.
// When the folder does not allow a new file (but the file itself is writable) it falls back to writing in place.
bool writeFileAtomic(const std::filesystem::path& p, std::string_view data);
// A new, empty folder with an unpredictable name (mode 0700) under the temporary folder, for scratch files. Nobody can create it
// beforehand or put a link in its place, which a name like /tmp/daemon-<pid> allows. nullopt when it cannot be made.
std::optional<std::filesystem::path> makeTempDir(std::string_view prefix);

// ---------------------------------------------------------------- Log

// Appends a timestamped line to $XDG_STATE_HOME/daemon/daemon.log (default ~/.local/state/daemon) and to stderr.
// The file is truncated at start-up once it exceeds 512 KiB. Safe to call from any thread.
void logLine(std::string_view msg);

}  // namespace ide
