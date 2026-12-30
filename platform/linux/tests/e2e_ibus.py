#!/usr/bin/python3
# SPDX-FileCopyrightText: 2026 Devamanussānaṃ
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
# Thử đầu-cuối: gõ qua ibus-daemon thật vào bộ gõ DhammaKey. Chạy bằng run_e2e.sh (dựng sẵn môi trường).
import gi, sys
gi.require_version('IBus', '1.0')
from gi.repository import IBus, GLib
IBus.init()
bus = IBus.Bus(); loop = GLib.MainLoop()
def run_for(ms): GLib.timeout_add(ms, loop.quit); loop.run()
ic = bus.create_input_context("dk-e2e")
ic.set_capabilities(1 | 8)                       # PREEDIT_TEXT | FOCUS
out, pre = [], ['']
ic.connect('commit-text', lambda c, t: out.append(t.get_text()))
ic.connect('update-preedit-text', lambda c, t, cur, vis: pre.__setitem__(0, t.get_text()))
ic.connect('hide-preedit-text', lambda c: pre.__setitem__(0, ''))
bus.set_global_engine("dhammakey"); ic.set_engine("dhammakey"); run_for(1500)
ic.focus_in(); run_for(300)
def key(ch, state=0, keycode=0):
    r = ic.process_key_event(ord(ch) if isinstance(ch, str) else ch, keycode, state); run_for(60); return r
fails = 0
def check(cond, msg):
    global fails
    if not cond: print("SAI:", msg); fails += 1
for c in "Vieejt ": key(c, 1 if c.isupper() else 0)
check("".join(out) == "Việt ", f"Telex ra {out}")
check(key(0x20, 4 | 1, 65), "Ctrl+Shift+Space phải được bộ gõ nhận")      # Việt → Pāli
key(0x20, 4 | 1, 65)                                                         # Pāli → Anh
out.clear(); pre[0] = ''
check(all(not key(c) for c in "aa "), "đã tắt thì phím đi thẳng")
check(out == [] and pre[0] == '', "đã tắt thì bộ gõ không chèn chữ")
key(0x20, 4 | 1, 65)                                                         # Anh → Việt
out.clear()
for c in "aa ": key(c)
check("".join(out) == "â ", f"bật lại, Telex aa → â ({out})")
key(0xffea, 108, 0)                                                          # Alt phải
check(key('a', 8, 30), "Alt phải + a nhận"); key(0xffea, 108, 1 << 30)
check(pre[0] == "ā", f"Alt phải + a ra ā ({pre[0]!r})")
# Tiếng Hoa (Beta): bật trong tệp cài đặt, chọn kiểu gõ, gõ pinyin, Cách chọn chữ đầu
import os
key(0xffea, 108, 1 << 30); ic.reset(); pre[0] = ''
with open(os.path.join(os.environ['XDG_CONFIG_HOME'], 'dhammakey', 'settings.ini'), 'a') as f: f.write("HanBeta=1\nMethod=5\n")
ic.focus_out(); run_for(200); ic.focus_in(); run_for(500)
out.clear()
for c in "nihao": key(c)
check(pre[0] == "ni hao", f"pinyin đang soạn ({pre[0]!r})")
key(' ')
check("".join(out) == "你好", f"Cách chọn chữ đầu ra 你好 ({out})")
print("e2e IBus:", "đạt" if not fails else f"{fails} lỗi"); sys.exit(1 if fails else 0)
