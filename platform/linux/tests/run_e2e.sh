#!/bin/bash
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
# Thử đầu-cuối bộ gõ IBus: ibus-daemon thật + Xvfb + engine vừa dựng. Dùng: run_e2e.sh <đường-dẫn-ibus-engine-dhammakey>
# Cần: ibus xvfb dbus-x11 python3-gi gir1.2-ibus-1.0 (Ubuntu).  Chạy không cần màn hình thật.
set -u
ENGINE="$(readlink -f "${1:?dùng: run_e2e.sh <ibus-engine-dhammakey>}")"
HERE="$(cd "$(dirname "$0")" && pwd)"
if [ -z "${DK_E2E_INNER:-}" ]; then DK_E2E_INNER=1 exec dbus-run-session -- bash "$0" "$ENGINE"; fi
T="$(mktemp -d)"; export XDG_CONFIG_HOME="$T/cfg" HOME="$T/home" DISPLAY=:97 IBUS_COMPONENT_PATH="$T/comp"; mkdir -p "$HOME" "$T/comp"
sed -e "s#@LIBEXEC@#$(dirname "$ENGINE")#" -e 's#@VERSION@#0.4.0#' -e 's#@ICON@##' "$HERE/../dhammakey.xml.in" \
  | sed "s#ibus-engine-dhammakey#$(basename "$ENGINE")#" > "$T/comp/dhammakey.xml"
Xvfb :97 >/dev/null 2>&1 & X=$!; sleep 1
ibus-daemon -r --panel disable --config disable >"$T/daemon.log" 2>&1 & D=$!; sleep 2
"$ENGINE" --ibus >"$T/engine.log" 2>&1 & E=$!; sleep 1
PY=python3; for p in /usr/bin/python3.12 /usr/bin/python3.11 /usr/bin/python3.10; do [ -x $p ] && $p -c "import gi" 2>/dev/null && PY=$p && break; done
(cd "$T" && $PY "$HERE/e2e_ibus.py" 2>&1 | grep -v "^$"); rc=${PIPESTATUS[0]}
kill $E $D $X 2>/dev/null; wait 2>/dev/null; exit $rc
