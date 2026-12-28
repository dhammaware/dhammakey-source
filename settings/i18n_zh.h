/*
 * SPDX-FileCopyrightText: 2026 Ujudhammo
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Ujudhammo. See LICENSE.
 */

// Bảng dịch Anh → Hoa (giản thể) cho Bảng điều khiển (28/12/2026). Khoá là đúng câu tiếng Anh;
// câu không có trong bảng giữ nguyên tiếng Anh. Thêm câu mới vào i18n_en.h thì thêm cả ở đây.
#pragma once
#include <QHash>
#include <QString>

static QString dkChinese(const QString& en) {
    static const QHash<QString, QString> kTable = {
        {QStringLiteral(R"DK(Switch typing mode)DK"), QStringLiteral(R"DK(切换输入方式)DK")},
        {QStringLiteral(R"DK(Quick on / off)DK"), QStringLiteral(R"DK(快速开关)DK")},
        {QStringLiteral(R"DK(Current mode ↔ English)DK"), QStringLiteral(R"DK(当前方式 ↔ 英文)DK")},
        {QStringLiteral(R"DK(Vietnamese → Pāli → Chinese → English)DK"), QStringLiteral(R"DK(越南语 → 巴利语 → 中文 → 英语)DK")},
        {QStringLiteral(R"DK(Vietnamese → Pāli → English)DK"), QStringLiteral(R"DK(越南语 → 巴利语 → 英语)DK")},
        {QStringLiteral(R"DK(Each press moves to the next mode. Chinese is skipped until you turn it on. Left-clicking the tray icon follows the same order.)DK"), QStringLiteral(R"DK(每按一次切换到下一种方式。未开启中文输入时跳过中文。左键单击托盘图标按同样的顺序切换。)DK")},
        {QStringLiteral(R"DK(Each press moves to the next mode: Vietnamese, Pāli, English.)DK"), QStringLiteral(R"DK(每按一次切换到下一种方式：越南语、巴利语、英语。)DK")},
        {QStringLiteral(R"DK(Switches to English; press again to return to the mode you were using.)DK"), QStringLiteral(R"DK(切换到英文；再按一次回到刚才使用的方式。)DK")},
        {QStringLiteral(R"DK(Pinyin → Chinese characters. After turning it on, press Ctrl + Shift + Space to switch to Chinese)DK"), QStringLiteral(R"DK(拼音 → 汉字。开启后，按 Ctrl + Shift + Space 切换到中文)DK")},
        {QStringLiteral(R"DK(Experimental, on Windows and Linux. Turn it on, then press <b>Ctrl + Shift + Space</b> to switch to Chinese, or choose <b>Chinese (Pinyin) · Beta</b> in the input method menu.)DK"), QStringLiteral(R"DK(试验功能，支持 Windows 和 Linux。开启后，按 <b>Ctrl + Shift + Space</b> 切换到中文，或在输入法菜单中选择<b>中文（拼音）· Beta</b>。)DK")},
        {QStringLiteral(R"DK(Experimental, on Windows and Linux. Turn it on, then press <b>Ctrl + Shift + Space</b> or left-click the tray icon to switch to Chinese; you can also right-click and choose <b>Chinese (Pinyin) · Beta</b>.)DK"), QStringLiteral(R"DK(试验功能，支持 Windows 和 Linux。开启后，按 <b>Ctrl + Shift + Space</b> 或左键单击托盘图标切换到中文；也可以右键选择<b>中文（拼音）· Beta</b>。)DK")},
        {QStringLiteral(R"DK(Type pinyin without tone marks; the characters appear right below the text)DK"), QStringLiteral(R"DK(输入不带声调的拼音，汉字显示在输入位置下方)DK")},
        {QStringLiteral(R"DK(Type a whole word or one syllable, then pick the characters. Type <b>v</b> for <b>ü</b>; <b>'</b> separates two syllables that could run together (xi'an).)DK"), QStringLiteral(R"DK(输入整个词或单个音节，然后选字。<b>ü</b> 用 <b>v</b> 输入；<b>'</b> 分隔容易混淆的音节（xi'an）。)DK")},
        {QStringLiteral(R"DK(While the candidate list is open)DK"), QStringLiteral(R"DK(候选窗口打开时)DK")},
        {QStringLiteral(R"DK(Space  →  first one)DK"), QStringLiteral(R"DK(空格  →  第一个)DK")},
        {QStringLiteral(R"DK(1 – 9  →  pick)DK"), QStringLiteral(R"DK(1 – 9  →  选字)DK")},
        {QStringLiteral(R"DK(- =  →  turn page)DK"), QStringLiteral(R"DK(- =  →  翻页)DK")},
        {QStringLiteral(R"DK(Enter  →  keep Latin)DK"), QStringLiteral(R"DK(Enter  →  保留字母)DK")},
        {QStringLiteral(R"DK(Esc  →  cancel)DK"), QStringLiteral(R"DK(Esc  →  取消)DK")},
        {QStringLiteral(R"DK('  →  split syllables)DK"), QStringLiteral(R"DK('  →  分隔音节)DK")},
        {QStringLiteral(R"DK(Switch typing mode: Ctrl + Shift + Space
Quick on / off: Ctrl + `

)DK"), QStringLiteral(R"DK(切换输入方式：Ctrl + Shift + Space
快速开关：Ctrl + `

)DK")},
        {QStringLiteral(R"DK(There is no information about a new version on the server yet. DhammaKey will try again later.)DK"), QStringLiteral(R"DK(服务器上暂无新版本信息。DhammaKey 会稍后再试。)DK")},
        {QStringLiteral(R"DK(Could not reach the update server. Please check the Internet connection and try again.)DK"), QStringLiteral(R"DK(无法连接更新服务器。请检查网络连接后再试。)DK")},
        {QStringLiteral(R"DK(The update server has a problem (code %1). Please try again later.)DK"), QStringLiteral(R"DK(更新服务器出现问题（代码 %1）。请稍后再试。)DK")},
        {QStringLiteral(R"DK(The update information on the server is not in the right format.)DK"), QStringLiteral(R"DK(服务器上的更新信息格式不正确。)DK")},
        {QStringLiteral(R"DK(General)DK"), QStringLiteral(R"DK(常规)DK")},
        {QStringLiteral(R"DK(Vietnamese)DK"), QStringLiteral(R"DK(越南语)DK")},
        {QStringLiteral(R"DK(Chinese · Beta)DK"), QStringLiteral(R"DK(中文 · Beta)DK")},
        {QStringLiteral(R"DK(Pāli and Sanskrit)DK"), QStringLiteral(R"DK(巴利语和梵语)DK")},
        {QStringLiteral(R"DK(Auto-off diacritics)DK"), QStringLiteral(R"DK(自动关闭加符号)DK")},
        {QStringLiteral(R"DK(Other keyboards)DK"), QStringLiteral(R"DK(其他输入法)DK")},
        {QStringLiteral(R"DK(Appearance)DK"), QStringLiteral(R"DK(外观)DK")},
        {QStringLiteral(R"DK(Updates)DK"), QStringLiteral(R"DK(更新)DK")},
        {QStringLiteral(R"DK(Feedback)DK"), QStringLiteral(R"DK(反馈)DK")},
        {QStringLiteral(R"DK(DhammaKey control panel)DK"), QStringLiteral(R"DK(DhammaKey 控制面板)DK")},
        {QStringLiteral(R"DK(Checking…)DK"), QStringLiteral(R"DK(正在检查…)DK")},
        {QStringLiteral(R"DK(Could not check: %1)DK"), QStringLiteral(R"DK(无法检查：%1)DK")},
        {QStringLiteral(R"DK(New version: DhammaKey %1)DK"), QStringLiteral(R"DK(新版本：DhammaKey %1)DK")},
        {QStringLiteral(R"DK(Changes: %1)DK"), QStringLiteral(R"DK(更新内容：%1)DK")},
        {QStringLiteral(R"DK(Download and install)DK"), QStringLiteral(R"DK(下载并安装)DK")},
        {QStringLiteral(R"DK(This is the latest version.)DK"), QStringLiteral(R"DK(当前已是最新版本。)DK")},
        {QStringLiteral(R"DK(Downloading DhammaKey %1…)DK"), QStringLiteral(R"DK(正在下载 DhammaKey %1…)DK")},
        {QStringLiteral(R"DK(The downloaded file is damaged or wrong (checksum mismatch). Please try again.)DK"), QStringLiteral(R"DK(下载的文件已损坏或不正确（校验值不符）。请再试一次。)DK")},
        {QStringLiteral(R"DK(Could not save the installer file.)DK"), QStringLiteral(R"DK(无法保存安装文件。)DK")},
        {QStringLiteral(R"DK(Downloaded. Opening the installer…)DK"), QStringLiteral(R"DK(下载完成，正在打开安装程序…)DK")},
        {QStringLiteral(R"DK(Please write your feedback.)DK"), QStringLiteral(R"DK(请填写反馈内容。)DK")},
        {QStringLiteral(R"DK(Feedback is not set up yet (Google Form ID missing).)DK"), QStringLiteral(R"DK(反馈功能尚未设置（缺少 Google 表单编号）。)DK")},
        {QStringLiteral(R"DK(Sending…)DK"), QStringLiteral(R"DK(正在发送…)DK")},
        {QStringLiteral(R"DK(Sent. Thank you!)DK"), QStringLiteral(R"DK(已发送，谢谢。)DK")},
        {QStringLiteral(R"DK(Could not send: %1)DK"), QStringLiteral(R"DK(未能发送：%1)DK")},
        {QStringLiteral(R"DK(No other Vietnamese input method is running.)DK"), QStringLiteral(R"DK(目前没有其他越南语输入法在运行。)DK")},
        {QStringLiteral(R"DK(%1 is running and may cause wrong marks.)DK"), QStringLiteral(R"DK(%1 正在运行，可能导致加符号出错。)DK")},
        {QStringLiteral(R"DK(Turn off %1)DK"), QStringLiteral(R"DK(关闭 %1)DK")},
        {QStringLiteral(R"DK(On Linux DhammaKey runs through IBus; choose DhammaKey in your keyboard (input source) settings. There is nothing to turn off.)DK"), QStringLiteral(R"DK(在 Linux 上，DhammaKey 通过 IBus 运行；请在键盘（输入源）设置中选择 DhammaKey。没有需要关闭的程序。)DK")},
        {QStringLiteral(R"DK(No other Vietnamese input method.)DK"), QStringLiteral(R"DK(没有其他越南语输入法。)DK")},
        {QStringLiteral(R"DK(macOS input methods in the input source list: %1.)DK"), QStringLiteral(R"DK(输入源列表中的 macOS 输入法：%1。)DK")},
        {QStringLiteral(R"DK(Turn off)DK"), QStringLiteral(R"DK(关闭)DK")},
        {QStringLiteral(R"DK(Turned off by DhammaKey: %1.)DK"), QStringLiteral(R"DK(DhammaKey 已关闭：%1。)DK")},
        {QStringLiteral(R"DK(Turn back on)DK"), QStringLiteral(R"DK(重新开启)DK")},
        {QStringLiteral(R"DK(Turn off %1 and stop it from starting with Windows?

%1 is not deleted. To use it again: Task Manager → Startup → %1 → Enable.)DK"), QStringLiteral(R"DK(要关闭 %1 并阻止它随 Windows 启动吗？

%1 不会被删除。如需再次使用：任务管理器 → 启动 → %1 → 启用。)DK")},
        {QStringLiteral(R"DK(Could not fully turn off %1 (administrator rights needed).

Open Task Manager → Startup → %1 → Disable, then quit %1 from the system tray.)DK"), QStringLiteral(R"DK(未能完全关闭 %1（需要管理员权限）。

请打开任务管理器 → 启动 → %1 → 禁用，然后在系统托盘中退出 %1。)DK")},
        {QStringLiteral(R"DK(Turn off %1?

macOS input methods are removed from the input source list; other programs are quit. Nothing is deleted.)DK"), QStringLiteral(R"DK(要关闭 %1 吗？

macOS 输入法会从输入源列表中移除；其他程序会退出。不会删除任何内容。)DK")},
        {QStringLiteral(R"DK(Could not turn off: %1.

Remove it in System Settings → Keyboard → Input Sources, or quit that program.)DK"), QStringLiteral(R"DK(未能关闭：%1。

请在系统设置 → 键盘 → 输入法中移除，或退出该程序。)DK")},
        {QStringLiteral(R"DK(The other Vietnamese typing program was quit. It may start again with the Mac.

Open Login Items in System Settings to turn it off?)DK"), QStringLiteral(R"DK(另一个越南语输入程序已退出，下次开机时可能会再次启动。

要打开系统设置中的“登录项”将它关闭吗？)DK")},
        {QStringLiteral(R"DK(Could not turn everything back on. Add it in System Settings → Keyboard → Input Sources.)DK"), QStringLiteral(R"DK(未能全部重新开启。请在系统设置 → 键盘 → 输入法中添加。)DK")},
        {QStringLiteral(R"DK(About DhammaKey)DK"), QStringLiteral(R"DK(关于 DhammaKey)DK")},
        {QStringLiteral(R"DK( · build )DK"), QStringLiteral(R"DK( · 构建号 )DK")},
        {QStringLiteral(R"DK(Terms of use)DK"), QStringLiteral(R"DK(使用条款)DK")},
        {QStringLiteral(R"DK(Third-party licenses and credits)DK"), QStringLiteral(R"DK(第三方许可与致谢)DK")},
        {QStringLiteral(R"DK(Convert text — DhammaKey)DK"), QStringLiteral(R"DK(文字编码转换 — DhammaKey)DK")},
        {QStringLiteral(R"DK(From)DK"), QStringLiteral(R"DK(源编码)DK")},
        {QStringLiteral(R"DK(Swap)DK"), QStringLiteral(R"DK(交换)DK")},
        {QStringLiteral(R"DK(To)DK"), QStringLiteral(R"DK(目标编码)DK")},
        {QStringLiteral(R"DK(Source text)DK"), QStringLiteral(R"DK(原文)DK")},
        {QStringLiteral(R"DK(Paste from clipboard)DK"), QStringLiteral(R"DK(从剪贴板粘贴)DK")},
        {QStringLiteral(R"DK(Convert ↓)DK"), QStringLiteral(R"DK(转换 ↓)DK")},
        {QStringLiteral(R"DK(Pāli letters are kept as they are)DK"), QStringLiteral(R"DK(巴利语字母保持原样)DK")},
        {QStringLiteral(R"DK(Result)DK"), QStringLiteral(R"DK(结果)DK")},
        {QStringLiteral(R"DK(Copy result)DK"), QStringLiteral(R"DK(复制结果)DK")},
        {QStringLiteral(R"DK(This charset stores accented capitals with lowercase codes (capital fonts draw them), so those letters come out in lowercase.)DK"), QStringLiteral(R"DK(此编码用小写字母的代码存储带符号的大写字母（由大写字体显示），因此这些字母会输出为小写。)DK")},
        {QStringLiteral(R"DK(Click to update)DK"), QStringLiteral(R"DK(点击更新)DK")},
        {QStringLiteral(R"DK(Off – type English)DK"), QStringLiteral(R"DK(关闭 – 输入英文)DK")},
        {QStringLiteral(R"DK(Could not check for updates.)DK"), QStringLiteral(R"DK(无法检查更新。)DK")},
        {QStringLiteral(R"DK(Update available)DK"), QStringLiteral(R"DK(有可用更新)DK")},
        {QStringLiteral(R"DK(DhammaKey %1 is available (you have %2).)DK"), QStringLiteral(R"DK(DhammaKey %1 已发布（当前版本 %2）。)DK")},
        {QStringLiteral(R"DK(You already have the latest version (%1).)DK"), QStringLiteral(R"DK(当前已是最新版本（%1）。)DK")},
        {QStringLiteral(R"DK(DhammaKey updated to %1. Takes effect when you reopen apps.)DK"), QStringLiteral(R"DK(DhammaKey 已更新到 %1。重新打开应用后生效。)DK")},
        {QStringLiteral(R"DK(Changes: %1

Update now?)DK"), QStringLiteral(R"DK(更新内容：%1

现在更新吗？)DK")},
        {QStringLiteral(R"DK(Update now?)DK"), QStringLiteral(R"DK(现在更新吗？)DK")},
        {QStringLiteral(R"DK(Invalid address.)DK"), QStringLiteral(R"DK(地址无效。)DK")},
        {QStringLiteral(R"DK(Could not open a network connection.)DK"), QStringLiteral(R"DK(无法打开网络连接。)DK")},
        {QStringLiteral(R"DK(Could not connect to the server.)DK"), QStringLiteral(R"DK(无法连接到服务器。)DK")},
        {QStringLiteral(R"DK(Could not connect. Please check the Internet connection.)DK"), QStringLiteral(R"DK(无法连接。请检查网络连接。)DK")},
        {QStringLiteral(R"DK(The connection was lost while downloading.)DK"), QStringLiteral(R"DK(下载时连接中断。)DK")},
        {QStringLiteral(R"DK(Cancelled.)DK"), QStringLiteral(R"DK(已取消。)DK")},
        {QStringLiteral(R"DK(The server returned error %1.)DK"), QStringLiteral(R"DK(服务器返回错误 %1。)DK")},
        {QStringLiteral(R"DK(Only HTTPS is used.)DK"), QStringLiteral(R"DK(仅使用 HTTPS。)DK")},
        {QStringLiteral(R"DK(<b>VNI</b>: tone marks by numbers:<br>1 acute · 2 grave · 3 hook above · 4 tilde · 5 dot below<br>6 â ê ô · 7 ơ ư · 8 ă · 9 đ<br>Examples: <b>a6</b> → â, <b>o7</b> → ơ, <b>d9</b> → đ, <b>Viet65</b> → Việt.)DK"), QStringLiteral(R"DK(<b>VNI</b>：用数字标声调：<br>1 锐声 · 2 玄声 · 3 问声 · 4 跌声 · 5 重声<br>6 â ê ô · 7 ơ ư · 8 ă · 9 đ<br>示例：<b>a6</b> → â、<b>o7</b> → ơ、<b>d9</b> → đ、<b>Viet65</b> → Việt。)DK")},
        {QStringLiteral(R"DK(<b>VIQR</b>: tone marks by symbols:<br>' acute · ` grave · ? hook above · ~ tilde · . dot below<br>^ â ê ô · + ơ ư · ( ă · dd đ<br>Examples: <b>a^</b> → â, <b>o+</b> → ơ, <b>dd</b> → đ, <b>Vie^.t</b> → Việt.)DK"), QStringLiteral(R"DK(<b>VIQR</b>：用符号标声调：<br>' 锐声 · ` 玄声 · ? 问声 · ~ 跌声 · . 重声<br>^ â ê ô · + ơ ư · ( ă · dd đ<br>示例：<b>a^</b> → â、<b>o+</b> → ơ、<b>dd</b> → đ、<b>Vie^.t</b> → Việt。)DK")},
        {QStringLiteral(R"DK(<b>Telex</b>: tone marks by letters:<br>s acute · f grave · r hook above · x tilde · j dot below · z remove the mark<br>aa â · ee ê · oo ô · aw ă · ow ơ · uw ư · dd đ<br>Examples: <b>aa</b> → â, <b>dd</b> → đ, <b>Vieetj</b> → Việt.)DK"), QStringLiteral(R"DK(<b>Telex</b>：用字母标声调：<br>s 锐声 · f 玄声 · r 问声 · x 跌声 · j 重声 · z 去掉声调<br>aa â · ee ê · oo ô · aw ă · ow ơ · uw ư · dd đ<br>示例：<b>aa</b> → â、<b>dd</b> → đ、<b>Vieetj</b> → Việt。)DK")},
        {QStringLiteral(R"DK(<p><b>DhammaKey</b> is an input method for Vietnamese, Pāli and Sanskrit, made for study, research and practice. It types Telex, VNI and VIQR; it types Pāli and Sanskrit with the Velthuis table and academic Unicode letters; and it switches between Vietnamese, English and Pāli.</p><p>DhammaKey does not replace other Vietnamese input methods. <b>DhammaWare</b> develops DhammaKey.</p>)DK"), QStringLiteral(R"DK(<p><b>DhammaKey</b> 是用于越南语、巴利语和梵语的输入法，服务于学习、研究与修习。支持 Telex、VNI 和 VIQR；以 Velthuis 表和 Unicode 学术字符输入巴利语和梵语；可在越南语、英语和巴利语之间切换。</p><p>DhammaKey 并不取代其他越南语输入法。DhammaKey 由 <b>DhammaWare</b> 开发。</p>)DK")},
        {QStringLiteral(R"DK(Version %1 · dāna)DK"), QStringLiteral(R"DK(版本 %1 · dāna)DK")},
        {QStringLiteral(R"DK(Copyright © %1 %2)DK"), QStringLiteral(R"DK(Copyright © %1 %2)DK")},
        {QStringLiteral(R"DK(Chinese (Beta))DK"), QStringLiteral(R"DK(中文（Beta）)DK")},
        {QStringLiteral(R"DK(How to type)DK"), QStringLiteral(R"DK(输入方法)DK")},
        {QStringLiteral(R"DK(Type pinyin without tone marks; type v for ü.
Space or 1–9: pick a character · Enter: keep the Latin letters
Esc: cancel · PgUp/PgDn: turn the page · ' separates syllables)DK"), QStringLiteral(R"DK(输入不带声调的拼音；ü 用 v 输入。
空格或 1–9：选字 · Enter：保留拉丁字母
Esc：取消 · PgUp/PgDn：翻页 · ' 分隔音节)DK")},
        {QStringLiteral(R"DK(Switch Vietnamese ↔ English)DK"), QStringLiteral(R"DK(切换越南语 ↔ 英语)DK")},
        {QStringLiteral(R"DK(Switches between Vietnamese and English typing. Press the keys shown on the right together.)DK"), QStringLiteral(R"DK(在越南语输入和英语输入之间切换。请同时按右侧所示的按键。)DK")},
        {QStringLiteral(R"DK(Ctrl + ` works too)DK"), QStringLiteral(R"DK(也可用 Ctrl + `)DK")},
        {QStringLiteral(R"DK(Control + ` works too if your keyboard has that key)DK"), QStringLiteral(R"DK(如果键盘有此键，也可用 Control + `)DK")},
        {QStringLiteral(R"DK(Enters or leaves Pāli mode. The typing table is in the <b>Pāli and Sanskrit</b> section.)DK"), QStringLiteral(R"DK(进入或退出巴利语模式。输入表见<b>巴利语和梵语</b>页。)DK")},
        {QStringLiteral(R"DK(Tray icon)DK"), QStringLiteral(R"DK(托盘图标)DK")},
        {QStringLiteral(R"DK(Left-click to switch, right-click for the menu)DK"), QStringLiteral(R"DK(左键切换输入方式，右键打开菜单)DK")},
        {QStringLiteral(R"DK(The DhammaKey icon sits at the right end of the taskbar, near the clock.)DK"), QStringLiteral(R"DK(DhammaKey 图标位于任务栏右端，时钟旁边。)DK")},
        {QStringLiteral(R"DK(Click the keyboard icon in the status bar and choose DhammaKey)DK"), QStringLiteral(R"DK(点击状态栏中的键盘图标，选择 DhammaKey)DK")},
        {QStringLiteral(R"DK(Dashed boxes are for Sanskrit)DK"), QStringLiteral(R"DK(虚线框用于梵语)DK")},
        {QStringLiteral(R"DK(Velthuis table (Ctrl + Shift + P))DK"), QStringLiteral(R"DK(Velthuis 输入表（Ctrl + Shift + P）)DK")},
        {QStringLiteral(R"DK(Press <b>Ctrl + Shift + P</b> to enter or leave Pāli mode. Type plain Latin letters; two of them join into one marked letter: <b>nibbaana</b> → nibbāna, <b>~naa.na</b> → ñāṇa. Capitals: <b>Aa</b> → Ā, <b>.T</b> → Ṭ.)DK"), QStringLiteral(R"DK(按 <b>Ctrl + Shift + P</b> 进入或退出巴利语模式。输入普通拉丁字母，两个字母合成一个带符号的字母：<b>nibbaana</b> → nibbāna、<b>~naa.na</b> → ñāṇa。大写：<b>Aa</b> → Ā、<b>.T</b> → Ṭ。)DK")},
        {QStringLiteral(R"DK(Velthuis table (Control + Shift + P))DK"), QStringLiteral(R"DK(Velthuis 输入表（Control + Shift + P）)DK")},
        {QStringLiteral(R"DK(Press <b>Control + Shift + P</b> to enter or leave Pāli mode. Type plain Latin letters; two of them join into one marked letter: <b>nibbaana</b> → nibbāna, <b>~naa.na</b> → ñāṇa. Capitals: <b>Aa</b> → Ā, <b>.T</b> → Ṭ.)DK"), QStringLiteral(R"DK(按 <b>Control + Shift + P</b> 进入或退出巴利语模式。输入普通拉丁字母，两个字母合成一个带符号的字母：<b>nibbaana</b> → nibbāna、<b>~naa.na</b> → ñāṇa。大写：<b>Aa</b> → Ā、<b>.T</b> → Ṭ。)DK")},
        {QStringLiteral(R"DK(Type)DK"), QStringLiteral(R"DK(类型)DK")},
        {QStringLiteral(R"DK(Report a bug)DK"), QStringLiteral(R"DK(报告问题)DK")},
        {QStringLiteral(R"DK(Suggest a feature)DK"), QStringLiteral(R"DK(功能建议)DK")},
        {QStringLiteral(R"DK(Include the DhammaKey and macOS versions)DK"), QStringLiteral(R"DK(附上 DhammaKey 和 macOS 版本号)DK")},
        {QStringLiteral(R"DK(Helps find the problem sooner. No other personal information is sent)DK"), QStringLiteral(R"DK(有助于更快找到问题。不发送其他个人信息)DK")},
        {QStringLiteral(R"DK(Send feedback)DK"), QStringLiteral(R"DK(发送反馈)DK")},
        {QStringLiteral(R"DK(Using DhammaKey 0.4.0)DK"), QStringLiteral(R"DK(正在使用 DhammaKey 0.4.0)DK")},
        {QStringLiteral(R"DK(Check for updates)DK"), QStringLiteral(R"DK(检查更新)DK")},
        {QStringLiteral(R"DK(Check for updates every week)DK"), QStringLiteral(R"DK(每周自动检查更新)DK")},
        {QStringLiteral(R"DK(When a new version is out, DhammaKey asks before downloading)DK"), QStringLiteral(R"DK(有新版本时，DhammaKey 会在下载前询问)DK")},
        {QStringLiteral(R"DK(Update automatically)DK"), QStringLiteral(R"DK(自动更新)DK")},
        {QStringLiteral(R"DK(Downloads and applies small patches in the background without asking; takes effect when you reopen apps)DK"), QStringLiteral(R"DK(在后台下载并应用小补丁，不再询问；重新打开应用后生效)DK")},
        {QStringLiteral(R"DK(What's new)DK"), QStringLiteral(R"DK(最新变化)DK")},
        {QStringLiteral(R"DK(Choose the language of this window. Section names and page content change right away)DK"), QStringLiteral(R"DK(选择此窗口的语言。栏目名称和页面内容会立即切换)DK")},
        {QStringLiteral(R"DK(Look of this window)DK"), QStringLiteral(R"DK(窗口外观)DK")},
        {QStringLiteral(R"DK(Light: bright and plain · Dark: easy on the eyes at night · Classic: the colour of palm-leaf paper)DK"), QStringLiteral(R"DK(浅色：明亮柔和 · 深色：夜间护眼 · 古典：贝叶纸色)DK")},
        {QStringLiteral(R"DK(Letter on the menu bar icon)DK"), QStringLiteral(R"DK(菜单栏图标上的字母)DK")},
        {QStringLiteral(R"DK(Native letters follow the script of the input method: Vi, Pā, अ, က, ก, 中, 한, あ, 喃. After changing this, click into a text field and the icon follows)DK"), QStringLiteral(R"DK(本地文字随输入方式的文字系统显示：Vi、Pā、अ、က、ก、中、한、あ、喃。更改后点击任一文本框，图标随之更新)DK")},
        {QStringLiteral(R"DK(Latin letters:  V · P · E)DK"), QStringLiteral(R"DK(拉丁字母：V · P · E)DK")},
        {QStringLiteral(R"DK(Native letters:  Vi · Pā · EN)DK"), QStringLiteral(R"DK(本地文字：Vi · Pā · EN)DK")},
        {QStringLiteral(R"DK(Choose DhammaKey from the keyboard icon on the menu bar)DK"), QStringLiteral(R"DK(在菜单栏的键盘图标中选择 DhammaKey)DK")},
        {QStringLiteral(R"DK(Off)DK"), QStringLiteral(R"DK(关)DK")},
        {QStringLiteral(R"DK(The Vietnamese input methods built into macOS (Telex, Simple Telex, VNI, VIQR) sit in the same input source list and are easy to pick by mistake. Programs such as OpenKey, EVKey, GoTiengViet… running together with DhammaKey transform the letters twice (wrong marks). Turning them off here deletes nothing: the macOS input methods can be added again in System Settings → Keyboard → Input Sources; other programs can be opened again from the Applications folder.)DK"), QStringLiteral(R"DK(macOS 自带的越南语输入法（Telex、Simple Telex、VNI、VIQR）与其他输入法同在一个列表中，容易选错。OpenKey、EVKey、GoTiengViet 等程序与 DhammaKey 同时运行时，字母会被转换两次（声调出错）。在此关闭不会删除任何内容：macOS 输入法可在系统设置 → 键盘 → 输入法中重新添加；其他程序可从“应用程序”文件夹中重新打开。)DK")},
        {QStringLiteral(R"DK(In the fields below, each key gives its own letter: no Vietnamese marks are added, Pāli letters and character sets are not changed. Leaving the field restores normal typing.)DK"), QStringLiteral(R"DK(在下列输入框中，按什么键就出什么字母：不加越南语符号，不转换巴利语字母，不转换编码。离开输入框后恢复正常输入。)DK")},
        {QStringLiteral(R"DK(Password fields)DK"), QStringLiteral(R"DK(密码框)DK")},
        {QStringLiteral(R"DK(Applies to password and PIN fields, in browsers (including private windows) and in apps. If turned off, typing <b>Tieengs</b> in a password field gives <b>Tiếng</b>, which makes it easy to mistype a password.)DK"), QStringLiteral(R"DK(适用于浏览器（包括无痕窗口）和应用中的密码框与 PIN 码框。如果关闭此项，在密码框中输入 <b>Tieengs</b> 会变成 <b>Tiếng</b>，容易输错密码。)DK")},
        {QStringLiteral(R"DK(Never alters a password. Best left on)DK"), QStringLiteral(R"DK(不会改动密码。建议开启)DK")},
        {QStringLiteral(R"DK(Web address bar)DK"), QStringLiteral(R"DK(网页地址栏)DK")},
        {QStringLiteral(R"DK(Web addresses have no diacritics. If you are used to typing <b>Vietnamese search words</b> straight into the address bar, <b>turn this off</b> so marks can still be typed there.)DK"), QStringLiteral(R"DK(网址不含声调符号。如果您习惯直接在地址栏中输入<b>越南语关键词</b>搜索，请<b>关闭</b>此项，以便在地址栏中仍可加声调。)DK")},
        {QStringLiteral(R"DK(Chrome, Edge, Firefox, Cốc Cốc…: web addresses are typed without added marks)DK"), QStringLiteral(R"DK(Chrome、Edge、Firefox、Cốc Cốc 等：输入网址时不加符号)DK")},
        {QStringLiteral(R"DK(Command-line windows)DK"), QStringLiteral(R"DK(命令行窗口)DK")},
        {QStringLiteral(R"DK(Commands and paths do not use Vietnamese marks, so typing turns off automatically to keep commands unchanged.)DK"), QStringLiteral(R"DK(命令和路径不使用越南语符号，因此自动关闭加符号，避免命令被改动。)DK")},
        {QStringLiteral(R"DK(Terminal, iTerm…: commands are typed unchanged)DK"), QStringLiteral(R"DK(Terminal、iTerm 等：命令保持原样)DK")},
        {QStringLiteral(R"DK(Email and number fields)DK"), QStringLiteral(R"DK(邮箱和数字框)DK")},
        {QStringLiteral(R"DK(Applies only to fields that the app declares as email, number or phone fields. Turn off if you need to type marks in those fields.)DK"), QStringLiteral(R"DK(仅适用于应用声明为邮箱、数字或电话号码的输入框。如需在这些框中输入声调，请关闭此项。)DK")},
        {QStringLiteral(R"DK(Email, number and phone fields: letters are typed without marks)DK"), QStringLiteral(R"DK(邮箱、数字和电话号码框：输入时不加符号)DK")},
        {QStringLiteral(R"DK(The menu bar icon shows the off state while you are in these fields. Changes here take effect as soon as you return to typing.)DK"), QStringLiteral(R"DK(在这些输入框中时，菜单栏图标显示为关闭状态。此处的更改在您回到输入时立即生效。)DK")},
        {QStringLiteral(R"DK(Shortcuts)DK"), QStringLiteral(R"DK(快捷键)DK")},
        {QStringLiteral(R"DK(Turn Vietnamese on / off)DK"), QStringLiteral(R"DK(开启 / 关闭越南语)DK")},
        {QStringLiteral(R"DK(Or choose "Off" in the menu of the menu bar icon; Control + ` also works if the keyboard has that key)DK"), QStringLiteral(R"DK(或在菜单栏图标的菜单中选择“关”；如果键盘有此键，也可用 Control + `)DK")},
        {QStringLiteral(R"DK(⌃ ⇧ Space)DK"), QStringLiteral(R"DK(⌃ ⇧ 空格)DK")},
        {QStringLiteral(R"DK(Turn Pāli typing on / off)DK"), QStringLiteral(R"DK(开启 / 关闭巴利语输入)DK")},
        {QStringLiteral(R"DK(Pāli Velthuis mode)DK"), QStringLiteral(R"DK(巴利语 Velthuis 模式)DK")},
        {QStringLiteral(R"DK(Choose the input method, open settings)DK"), QStringLiteral(R"DK(选择输入方式，打开设置)DK")},
        {QStringLiteral(R"DK(Click the DhammaKey icon on the menu bar)DK"), QStringLiteral(R"DK(点击菜单栏上的 DhammaKey 图标)DK")},
        {QStringLiteral(R"DK(Niggahīta letter)DK"), QStringLiteral(R"DK(Niggahīta 字母)DK")},
        {QStringLiteral(R"DK(Niggahīta is written <b>ṃ</b> (dot below, VRI edition) or <b>ṁ</b> (dot above, PTS edition). Choose one and keep to it; changing it here also changes the Option + m key.)DK"), QStringLiteral(R"DK(Niggahīta 写作 <b>ṃ</b>（下加点，VRI 版）或 <b>ṁ</b>（上加点，PTS 版）。请选定一种并保持一致；在此更改也会同时改变 Option + m 键。)DK")},
        {QStringLiteral(R"DK(How the niggahīta nasal is written in Pāli)DK"), QStringLiteral(R"DK(巴利语鼻音 niggahīta 的写法)DK")},
        {QStringLiteral(R"DK(ṃ  dot below (VRI))DK"), QStringLiteral(R"DK(ṃ  下加点（VRI）)DK")},
        {QStringLiteral(R"DK(ṁ  dot above (PTS))DK"), QStringLiteral(R"DK(ṁ  上加点（PTS）)DK")},
        {QStringLiteral(R"DK(Pāli mode (Velthuis))DK"), QStringLiteral(R"DK(巴利语模式（Velthuis）)DK")},
        {QStringLiteral(R"DK(Press <b>Control + Shift + P</b> to enter or leave Pāli mode. In this mode, type plain Latin letters: <b>nibbaana</b> → nibbāna, <b>sa"ngha</b> → saṅgha, <b>~naa.na</b> → ñāṇa. The full list of combinations is below.)DK"), QStringLiteral(R"DK(按 <b>Control + Shift + P</b> 进入或退出巴利语模式。在此模式下输入普通拉丁字母：<b>nibbaana</b> → nibbāna、<b>sa"ngha</b> → saṅgha、<b>~naa.na</b> → ñāṇa。完整组合见下表。)DK")},
        {QStringLiteral(R"DK(Quick typing with Option + key)DK"), QStringLiteral(R"DK(用 Option + 字母快速输入)DK")},
        {QStringLiteral(R"DK(Hold <b>Option</b> (left or right) and press a letter from the table. Add <b>Shift</b> for a capital (Option + Shift + a → Ā). It works in the middle of a word too: <b>nibb</b> + Option + <b>a</b> + <b>na</b> → nibbāna.)DK"), QStringLiteral(R"DK(按住 <b>Option</b>（左右均可），再按表中的字母。加 <b>Shift</b> 输入大写（Option + Shift + a → Ā）。词中也可使用：<b>nibb</b> + Option + <b>a</b> + <b>na</b> → nibbāna。)DK")},
        {QStringLiteral(R"DK(Works while typing Vietnamese, no need to change mode)DK"), QStringLiteral(R"DK(输入越南语时即可使用，无需切换模式)DK")},
        {QStringLiteral(R"DK(Dashed boxes (ṣ ś ṛ ḥ) are for Sanskrit.)DK"), QStringLiteral(R"DK(虚线框（ṣ ś ṛ ḥ）用于梵语。)DK")},
        {QStringLiteral(R"DK(Velthuis table)DK"), QStringLiteral(R"DK(Velthuis 输入表)DK")},
        {QStringLiteral(R"DK(Type plain Latin letters; two letters combine into one letter with a mark. Capitals: <b>Aa</b> → Ā, <b>.T</b> → Ṭ. Double letters are typed one after another: <b>.t.t</b> → ṭṭ, <b>~n~n</b> → ññ.)DK"), QStringLiteral(R"DK(输入普通拉丁字母，两个字母合成一个带符号的字母。大写：<b>Aa</b> → Ā、<b>.T</b> → Ṭ。重复字母连续输入：<b>.t.t</b> → ṭṭ、<b>~n~n</b> → ññ。)DK")},
        {QStringLiteral(R"DK(In Pāli mode (Control + Shift + P). Dashed boxes are for Sanskrit)DK"), QStringLiteral(R"DK(巴利语模式下使用（Control + Shift + P）。虚线框用于梵语)DK")},
        {QStringLiteral(R"DK(Input method)DK"), QStringLiteral(R"DK(输入方式)DK")},
        {QStringLiteral(R"DK(Vietnamese input method)DK"), QStringLiteral(R"DK(越南语输入方式)DK")},
        {QStringLiteral(R"DK(Telex: aa → â, s → acute · VNI: a6 → â, 1 → acute · VIQR: a^ → â, ' → acute)DK"), QStringLiteral(R"DK(Telex：aa → â，s → 锐声 · VNI：a6 → â，1 → 锐声 · VIQR：a^ → â，' → 锐声)DK")},
        {QStringLiteral(R"DK(New-style tone placement)DK"), QStringLiteral(R"DK(新式声调位置)DK")},
        {QStringLiteral(R"DK(Chooses where the mark goes in the vowel groups oa, oe, uy.<br>On: <b>hoà</b>, <b>thuỷ</b> (new style). Off: <b>hòa</b>, <b>thủy</b> (old style).)DK"), QStringLiteral(R"DK(选择声调在 oa、oe、uy 韵母上的位置。<br>开：<b>hoà</b>、<b>thuỷ</b>（新式）。关：<b>hòa</b>、<b>thủy</b>（旧式）。)DK")},
        {QStringLiteral(R"DK(On: hoà, thuỷ · Off: hòa, thủy)DK"), QStringLiteral(R"DK(开：hoà, thuỷ · 关：hòa, thủy)DK")},
        {QStringLiteral(R"DK(Spell check)DK"), QStringLiteral(R"DK(拼写检查)DK")},
        {QStringLiteral(R"DK(On: typing <b>buddha</b>, <b>majjhima</b>… is not turned into Vietnamese.<br>Off: the input method always tries to add Vietnamese marks.)DK"), QStringLiteral(R"DK(开：输入 <b>buddha</b>、<b>majjhima</b> 等不会变成越南语。<br>关：输入法总是尝试加越南语符号。)DK")},
        {QStringLiteral(R"DK(Words that are not Vietnamese keep the keys as typed (buddha, majjhima))DK"), QStringLiteral(R"DK(非越南语词保留原按键（buddha, majjhima）)DK")},
        {QStringLiteral(R"DK(Telex: a lone w becomes ư)DK"), QStringLiteral(R"DK(Telex：单独的 w 变为 ư)DK")},
        {QStringLiteral(R"DK(For Telex only. On: <b>w</b> at the start of a word gives <b>ư</b>; type <b>ww</b> to get the letter w.<br>Off: w is used only to add the horn mark (uw → ư, ow → ơ).)DK"), QStringLiteral(R"DK(仅用于 Telex。开：词首的 <b>w</b> 输出 <b>ư</b>；输入 <b>ww</b> 得到字母 w。<br>关：w 只用于加弯钩符号（uw → ư，ow → ơ）。)DK")},
        {QStringLiteral(R"DK(w at the start of a word gives ư; ww gives w)DK"), QStringLiteral(R"DK(词首输入 w 得 ư；ww 得 w)DK")},
        {QStringLiteral(R"DK(Character set)DK"), QStringLiteral(R"DK(字符编码)DK")},
        {QStringLiteral(R"DK(The character set decides the <b>code</b> of the letters typed.<br>Use <b>precomposed Unicode</b> for everything ordinary. The old sets (TCVN3, VNI, VPS…) are only for documents that use old fonts, and the matching font must be chosen.)DK"), QStringLiteral(R"DK(字符编码决定输入文字的<b>代码</b>。<br>日常使用请选 <b>Unicode 预组合</b>。旧编码（TCVN3、VNI、VPS 等）仅用于编辑使用旧字体的文档，并须选用相应字体。)DK")},
        {QStringLiteral(R"DK(For old documents in fonts such as .VnTime, VNI-Times… Pāli letters are still output as Unicode)DK"), QStringLiteral(R"DK(用于 .VnTime、VNI-Times 等旧字体文档。巴利语字母仍以 Unicode 输出)DK")},
        {QStringLiteral(R"DK(Precomposed Unicode (default))DK"), QStringLiteral(R"DK(Unicode 预组合（默认）)DK")},
        {QStringLiteral(R"DK(Combining Unicode)DK"), QStringLiteral(R"DK(Unicode 组合)DK")},
        {QStringLiteral(R"DK(NCR decimal · &#7879;)DK"), QStringLiteral(R"DK(NCR 十进制 · &#7879;)DK")},
        {QStringLiteral(R"DK(NCR hexadecimal · &#x1EC7;)DK"), QStringLiteral(R"DK(NCR 十六进制 · &#x1EC7;)DK")},
        {QStringLiteral(R"DK(Include the DhammaKey and Windows versions)DK"), QStringLiteral(R"DK(附上 DhammaKey 和 Windows 版本号)DK")},
        {QStringLiteral(R"DK(Letter on the system tray icon)DK"), QStringLiteral(R"DK(系统托盘图标上的字母)DK")},
        {QStringLiteral(R"DK(Mode notice position)DK"), QStringLiteral(R"DK(输入方式提示的位置)DK")},
        {QStringLiteral(R"DK(A small notice shows briefly when you switch between V, P and E)DK"), QStringLiteral(R"DK(在 V、P、E 之间切换时，短暂显示小提示)DK")},
        {QStringLiteral(R"DK(Below the wheel in the menu bar)DK"), QStringLiteral(R"DK(菜单栏法轮下方)DK")},
        {QStringLiteral(R"DK(Near where you are typing)DK"), QStringLiteral(R"DK(正在输入的位置附近)DK")},
        {QStringLiteral(R"DK(Next to the tray wheel)DK"), QStringLiteral(R"DK(系统托盘法轮旁)DK")},
        {QStringLiteral(R"DK(Remind me when another input method is running)DK"), QStringLiteral(R"DK(有其他输入法运行时提醒)DK")},
        {QStringLiteral(R"DK(At most one reminder a day)DK"), QStringLiteral(R"DK(每天最多提醒一次)DK")},
        {QStringLiteral(R"DK(The system tray icon shows the off state while you are in these fields. Changes here take effect as soon as you return to typing.)DK"), QStringLiteral(R"DK(在这些输入框中时，系统托盘图标显示为关闭状态。此处的更改在您回到输入时立即生效。)DK")},
        {QStringLiteral(R"DK(Or left-click the wheel icon in the system tray)DK"), QStringLiteral(R"DK(或左键点击系统托盘中的法轮图标)DK")},
        {QStringLiteral(R"DK(Right-click the icon in the system tray)DK"), QStringLiteral(R"DK(右键点击系统托盘中的图标)DK")},
        {QStringLiteral(R"DK(Niggahīta is written <b>ṃ</b> (dot below, VRI edition) or <b>ṁ</b> (dot above, PTS edition). Choose one and keep to it; changing it here also changes the Alt + m key.)DK"), QStringLiteral(R"DK(Niggahīta 写作 <b>ṃ</b>（下加点，VRI 版）或 <b>ṁ</b>（上加点，PTS 版）。请选定一种并保持一致；在此更改也会同时改变 Alt + m 键。)DK")},
        {QStringLiteral(R"DK(Press <b>Ctrl + Shift + P</b> to enter or leave Pāli mode. In this mode, type plain Latin letters: <b>nibbaana</b> → nibbāna, <b>sa"ngha</b> → saṅgha, <b>~naa.na</b> → ñāṇa. The full list of combinations is below.)DK"), QStringLiteral(R"DK(按 <b>Ctrl + Shift + P</b> 进入或退出巴利语模式。在此模式下输入普通拉丁字母：<b>nibbaana</b> → nibbāna、<b>sa"ngha</b> → saṅgha、<b>~naa.na</b> → ñāṇa。完整组合见下表。)DK")},
        {QStringLiteral(R"DK(Quick typing with Alt (left or right) + key)DK"), QStringLiteral(R"DK(用 Alt（左或右）+ 字母快速输入)DK")},
        {QStringLiteral(R"DK(Hold the <b>Alt</b> key (left or right) and press a letter from the table. Add <b>Shift</b> for a capital (Alt + Shift + a → Ā). It works in the middle of a word too: <b>nibb</b> + Alt + <b>a</b> + <b>na</b> → nibbāna.)DK"), QStringLiteral(R"DK(按住 <b>Alt</b>（左右均可），再按表中的字母。加 <b>Shift</b> 输入大写（Alt + Shift + a → Ā）。词中也可使用：<b>nibb</b> + Alt + <b>a</b> + <b>na</b> → nibbāna。)DK")},
        {QStringLiteral(R"DK(In Pāli mode (Ctrl + Shift + P). Dashed boxes are for Sanskrit)DK"), QStringLiteral(R"DK(巴利语模式下使用（Ctrl + Shift + P）。虚线框用于梵语)DK")},
        {QStringLiteral(R"DK(Start DhammaKey with Windows)DK"), QStringLiteral(R"DK(开机时启用 DhammaKey)DK")},
        {QStringLiteral(R"DK(Makes DhammaKey the default input method of Windows. Off: back to the previous input method; DhammaKey can still be chosen with Win+Space)DK"), QStringLiteral(R"DK(将 DhammaKey 设为 Windows 默认输入法。关闭后恢复原来的输入法，仍可用 Win+Space 选择 DhammaKey)DK")},
        {QStringLiteral(R"DK(On: Windows uses DhammaKey every time it starts.<br>Off: Windows uses the previous input method; when needed, press <b>Win + Space</b> to choose DhammaKey.)DK"), QStringLiteral(R"DK(开：Windows 每次启动时使用 DhammaKey。<br>关：Windows 使用原来的输入法；需要时按 <b>Win + Space</b> 选择 DhammaKey。)DK")},
        {QStringLiteral(R"DK(Running UniKey, EVKey, GoTiengViet, OpenKey, Vietkey and others together with DhammaKey transforms the letters twice (wrong marks). Turning one off does not delete it; to use it again, open Task Manager → Startup → Enable.)DK"), QStringLiteral(R"DK(UniKey、EVKey、GoTiengViet、OpenKey、Vietkey 等与 DhammaKey 同时运行时，字母会被转换两次（声调出错）。关闭它们不会删除程序；如需再次使用，请打开任务管理器 → 启动 → 启用。)DK")},
        {QStringLiteral(R"DK(Please describe your feedback or the problem (what you typed, in which app, what came out)…)DK"), QStringLiteral(R"DK(请写下您的意见或遇到的问题（输入了什么、在哪个软件中、结果如何）…)DK")},
        {QStringLiteral(R"DK(Email or other contact (optional))DK"), QStringLiteral(R"DK(邮箱或其他联系方式（选填）)DK")},
        {QStringLiteral(R"DK(Light)DK"), QStringLiteral(R"DK(浅色)DK")},
        {QStringLiteral(R"DK(Dark)DK"), QStringLiteral(R"DK(深色)DK")},
        {QStringLiteral(R"DK(Classic)DK"), QStringLiteral(R"DK(古典)DK")},
        {QStringLiteral(R"DK(Minimize)DK"), QStringLiteral(R"DK(最小化)DK")},
        {QStringLiteral(R"DK(Close)DK"), QStringLiteral(R"DK(关闭)DK")},
        {QStringLiteral(R"DK(Typing has no marks in these fields. Changes here take effect as soon as you return to typing. Web address bar and email fields on the Mac are in development.)DK"), QStringLiteral(R"DK(在这些输入框中输入时不加符号。此处的更改在您回到输入时立即生效。Mac 上的网页地址栏和邮箱框功能正在开发中。)DK")},
        {QStringLiteral(R"DK(Chinese typing (Beta))DK"), QStringLiteral(R"DK(中文输入（Beta）)DK")},
        {QStringLiteral(R"DK(Pinyin → Chinese characters. After turning it on, click the tray icon: Vietnamese → Chinese → English)DK"), QStringLiteral(R"DK(拼音 → 汉字。开启后点击托盘图标：越南语 → 中文 → 英语)DK")},
        {QStringLiteral(R"DK(Pinyin → Chinese characters. After turning it on, choose Chinese (Pinyin) · Beta in the input method menu)DK"), QStringLiteral(R"DK(拼音 → 汉字。开启后，在输入法菜单中选择 中文（拼音）· Beta)DK")},
        {QStringLiteral(R"DK(Experimental, on Windows and Linux. Turn it on, then choose <b>Chinese (Pinyin) · Beta</b> in the tray icon menu.<br>Type pinyin without tone marks (ü is typed as <b>v</b>); the candidate list appears right below the text. <b>Space</b> or <b>1–9</b>: pick a character · <b>Enter</b>: keep the Latin letters as typed · <b>Esc</b>: cancel · <b>PgUp/PgDn</b> or <b>- / =</b>: turn the page · <b>'</b> separates syllables (xi'an).)DK"), QStringLiteral(R"DK(试验功能，支持 Windows 和 Linux。开启后，在托盘图标菜单中选择<b>中文（拼音）· Beta</b>。<br>输入不带声调的拼音（ü 用 <b>v</b> 输入）；候选窗口显示在文字正下方。<b>空格</b>或 <b>1–9</b>：选字 · <b>Enter</b>：保留拉丁字母 · <b>Esc</b>：取消 · <b>PgUp/PgDn</b> 或 <b>- / =</b>：翻页 · <b>'</b> 分隔音节（xi'an）。)DK")},
        {QStringLiteral(R"DK(Experimental, on Windows and Linux. Turn it on, then choose <b>Chinese (Pinyin) · Beta</b> in the input method menu on the system bar.<br>Type pinyin without tone marks (ü is typed as <b>v</b>); the candidate list appears right below the text. <b>Space</b> or <b>1–9</b>: pick a character · <b>Enter</b>: keep the Latin letters as typed · <b>Esc</b>: cancel · <b>PgUp/PgDn</b> or <b>- / =</b>: turn the page · <b>'</b> separates syllables (xi'an).)DK"), QStringLiteral(R"DK(试验功能，支持 Windows 和 Linux。开启后，在系统栏的输入法菜单中选择<b>中文（拼音）· Beta</b>。<br>输入不带声调的拼音（ü 用 <b>v</b> 输入）；候选窗口显示在文字正下方。<b>空格</b>或 <b>1–9</b>：选字 · <b>Enter</b>：保留拉丁字母 · <b>Esc</b>：取消 · <b>PgUp/PgDn</b> 或 <b>- / =</b>：翻页 · <b>'</b> 分隔音节（xi'an）。)DK")},
        {QStringLiteral(R"DK(Chinese script)DK"), QStringLiteral(R"DK(汉字字形)DK")},
        {QStringLiteral(R"DK(Characters shown in the candidate list when typing Chinese)DK"), QStringLiteral(R"DK(中文输入时候选窗口中显示的文字)DK")},
        {QStringLiteral(R"DK(Simplified  汉字)DK"), QStringLiteral(R"DK(简体  汉字)DK")},
        {QStringLiteral(R"DK(Traditional  漢字)DK"), QStringLiteral(R"DK(繁体  漢字)DK")},
        {QStringLiteral(R"DK(<b>Simplified</b> is the simplified script (汉字, default); <b>Traditional</b> is the traditional script (漢字), following the neutral Traditional standard. A change here takes effect when you return to typing.)DK"), QStringLiteral(R"DK(<b>简体</b>是简化字（汉字，默认）；<b>繁体</b>是传统字（漢字），采用中性繁体标准。此处更改在您回到输入时生效。)DK")},
        {QStringLiteral(R"DK(Unicode (precomposed))DK"), QStringLiteral(R"DK(Unicode（预组合）)DK")},
        {QStringLiteral(R"DK(Unicode (combining))DK"), QStringLiteral(R"DK(Unicode（组合）)DK")},
        {QStringLiteral(R"DK(NCR decimal)DK"), QStringLiteral(R"DK(NCR 十进制)DK")},
        {QStringLiteral(R"DK(NCR hexadecimal)DK"), QStringLiteral(R"DK(NCR 十六进制)DK")},
        {QStringLiteral(R"DK(Using DhammaKey )DK"), QStringLiteral(R"DK(正在使用 DhammaKey )DK")},
    };
    // Chú thích (i) được bọc trong <div style='white-space:normal'>…</div>: tra phần bên trong rồi bọc lại
    static const QString pre = QStringLiteral("<div style='white-space:normal'>"), post = QStringLiteral("</div>");
    if (en.startsWith(pre) && en.endsWith(post)) {
        const QString inner = en.mid(pre.size(), en.size() - pre.size() - post.size());
        const auto it = kTable.constFind(inner);
        return it == kTable.constEnd() ? en : pre + it.value() + post;
    }
    // Dòng phiên bản ở trang Cập nhật: "Using DhammaKey 0.4.1"
    static const QString using_ = QStringLiteral("Using DhammaKey ");
    if (en.startsWith(using_)) return kTable.value(using_, using_) + en.mid(using_.size());
    return kTable.value(en, en);
}
