#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Fails when anything in a staged tree needs a newer glibc than the packages promise.   tools/check-glibc.sh <stage> [max]
set -euo pipefail
stage="$1"; max="${2:-2.38}"; bad=0
while IFS= read -r -d '' f; do
  # ABI marker versions (GLIBC_ABI_GNU2_TLS, ...) exist only in recent glibc; DT_RELR has been there since 2.36.
  tags="$(objdump -p "$f" 2>/dev/null | grep -o 'GLIBC_ABI_[A-Z0-9_]*' | grep -vx GLIBC_ABI_DT_RELR | sort -u | tr '\n' ' ')" || true
  [[ -z "$tags" ]] || { echo "$f needs $tags(missing from older glibc)"; bad=1; }
  newest="$(objdump -T "$f" 2>/dev/null | grep -o 'GLIBC_[0-9][0-9.]*' | sed 's/GLIBC_//' | sort -Vu | tail -1)" || true
  [[ -z "$newest" || "$(printf '%s\n%s\n' "$newest" "$max" | sort -V | tail -1)" == "$max" ]] && continue
  echo "$f needs glibc $newest (limit $max):"; objdump -T "$f" | grep "GLIBC_$newest" | awk '{print "  " $NF}'; bad=1
done < <(find "$stage/usr/bin" "$stage/usr/lib" -type f -print0)
exit $bad
