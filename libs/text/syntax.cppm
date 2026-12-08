// SPDX-License-Identifier: MIT
// daemon.text.syntax — the syntax highlighter lives in darksister (darksister.syntax); this module keeps Daemon's names.
export module daemon.text.syntax;
export import darksister.syntax;

export namespace ide {
using darksister::Tok;
using darksister::Lang;
using darksister::languages;
using darksister::langForPath;
using darksister::Highlighter;
namespace detail {
using darksister::detail::StNormal;
using darksister::detail::StBlock;
using darksister::detail::StTripleD;
using darksister::detail::StTripleS;
using darksister::detail::StBacktick;
using darksister::detail::StRaw;
using darksister::detail::RawCtx;
using darksister::detail::ScanEnv;
using darksister::detail::scanLine;
using darksister::detail::isIdentStart;
using darksister::detail::isIdentChar;
}  // namespace detail
}  // namespace ide
