// SPDX-License-Identifier: GPL-3.0-or-later
// daemon.util — UTF-8 helpers, file I/O and a tiny PNG writer (used for --screenshot).
export module daemon.base.util;
import std;

export namespace ide {

// ---------------------------------------------------------------- UTF-8

constexpr char32_t kReplacementChar = 0xFFFD;

// Decodes one code point starting at s[i] and advances i. Invalid input yields U+FFFD
// and consumes a single byte, so iteration always terminates.
char32_t decodeUtf8(std::string_view s, std::size_t& i);

void appendUtf8(std::string& out, char32_t c);

// Byte index of the code point that follows the one starting at i.
inline std::size_t utf8Next(std::string_view s, std::size_t i) {
    if (i >= s.size()) return s.size();
    decodeUtf8(s, i);
    return i;
}

// Byte index of the code point that precedes position i.
inline std::size_t utf8Prev(std::string_view s, std::size_t i) {
    if (i == 0) return 0;
    --i;
    while (i > 0 && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80) --i;
    return i;
}

inline std::size_t utf8Length(std::string_view s) {
    std::size_t n = 0;
    for (std::size_t i = 0; i < s.size(); ++n) decodeUtf8(s, i);
    return n;
}

// Display column (in cells) of byte offset `byteCol`, expanding tabs.
int displayCol(std::string_view line, int byteCol, int tabWidth);

// Byte offset whose display column is closest to `dcol` (snapping to a boundary).
int byteColAt(std::string_view line, int dcol, int tabWidth);

// ---------------------------------------------------------------- Files

std::optional<std::string> readFile(const std::filesystem::path& p);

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

// ---------------------------------------------------------------- PNG (stored deflate)

std::uint32_t crc32(std::uint32_t crc, const std::uint8_t* d, std::size_t n);

// Writes an 8-bit RGBA image. Uses uncompressed deflate blocks: big files, zero dependencies.
bool writePng(const std::filesystem::path& path, std::uint32_t w, std::uint32_t h,
                     std::span<const std::uint8_t> rgba);

}  // namespace ide
