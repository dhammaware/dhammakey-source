### 0.4.1
- New switch "Show a notice when the typing style changes" in "Appearance": off by default on Windows, on by default on macOS.
- The control panel gathers the languages in one "Languages & input" section; use "Set up" to adjust each one. "About DhammaKey" can also be opened from "Updates".
- A shorter tray menu: one line per language, click to switch; "Typing style" lists the styles of the current language. "Check for updates" and "About DhammaKey" are in the control panel, "Updates" section.
- The interface now also comes in Burmese, Thai, Korean, Japanese and Traditional Chinese (Beta): choose it in the "Appearance" section.
- Chinese typing (Beta) on Windows, macOS and Linux: type pinyin to get Chinese characters, Simplified or Traditional, processed on your computer. Off by default; turn it on in the control panel, "Languages & input" section, then press Control + Shift + Space to switch to Chinese.
- Chinese (Beta): abbreviated pinyin (nh gives 你好), Chinese punctuation, tap Shift alone to switch Chinese / English.
- Control panel: drag any empty area to move the window.
- Step-by-step installer on Windows and Linux: Welcome, License, Installing, Done.
- Text converter ("Convert text…" in the tray menu): paste a passage, pick the source and target among 10 charsets (Unicode, TCVN3, VNI, VPS, VISCII, VIQR, CP 1258, NCR…), click Convert, then copy the result. Pāli letters are kept.
- A more compact control panel that fits the screen without scrolling.
- [Win] The tray menu is now arranged in groups and is shorter.
- The interface is now also available in Chinese (Simplified), besides Vietnamese and English: choose "中文" in the "Appearance" section.
- When "Check for updates" in the tray menu finds a new version, the notice now says "Click to update": clicking it opens the control panel and downloads the installer right away.
- Control + Shift + Space cycles the typing mode: Vietnamese → Pāli → Chinese → English (Chinese is skipped until you turn it on; not yet on macOS); left-clicking the tray icon on Windows follows the same order. Control + ` turns the current mode on or off. The shortcuts are named in the "General" section. The tray menu no longer has "Off – type English".
- The tray icon shows 中 while typing Chinese; the Chinese page has a typing guide.
- [Win] The tray icon is the ṃ key showing the current input: Vi (Vietnamese), Pā (Pāli), EN (English), and a red Vi when another keyboard conflicts. The orange Dhamma wheel is kept for the DhammaWare Hub.
- The typing-mode popup and the "Check for updates" notice share one position and one look: frosted purple glass with four rounded corners.
- "About DhammaKey": smaller logo; the footer is only "Copyright © 2026", with no member names. The ™ marks are gone everywhere; the Control Panel footer is also just the copyright line; the eight-letter Dhamma wheel stays still.
- [Mac] Fixed the "Other keyboards" page: turning off a Vietnamese input source could silently fail when that source was the one currently selected (macOS refuses to disable the active source); it now switches to DhammaKey first.
- [Mac] The keyboard now detects and turns off macOS's built-in Telex/Simple Telex the first time it activates, without needing to open the control panel (which can be blocked by Gatekeeper before signing). Other Vietnamese typing programs (OpenKey, EVKey…) are still only turned off when asked on the "Other keyboards" page.
- [Mac] New 6-page installer ("DhammaKey Installer.app" in the .dmg): language, introduction, license, default typing method, asking to turn off other keyboards, progress. The `Cai-dat.command` script is still included for when it's needed.
- [Mac] Fixed a serious bug (found when testing on real hardware, 25/11/2026): after installing, typing stopped working entirely, because the copy placed in `~/Library/Input Methods` still carried macOS's "downloaded from the internet" quarantine flag — macOS silently refused to run the keyboard, with no clear error, just no characters typed at all. Both the installer and `Cai-dat.command` now strip this flag from the copy.
- [Mac] Fixed Telex and Simple Telex still appearing next to DhammaKey in the same input menu: the installer now enables DhammaKey before turning off macOS's Vietnamese sources, and reports any source it could not turn off instead of saying "Installation complete". The automatic turn-off on first use now retries on later activations until it succeeds, instead of giving up after one attempt.
- Interface refinements.

### 0.4.0
- Interface language: the "Language" option (Tiếng Việt | English) on the Appearance page. Section names and page content of the control panel change right away; the About window follows the chosen language when opened.
- [Win] The right-click menu of the tray icon has "Check for updates", which opens the Updates page directly.
- [Win] The tray menu follows the chosen language.
- [Mac] First version for macOS, with the same version number as Windows. Telex, VNI and VIQR typing; Pāli and Sanskrit with the Option key; Control + Shift + Space turns Vietnamese on and off; diacritics turn off by themselves in password fields.
- [Mac] The input method's menu on the menu bar has "Control panel" and "Check for updates", in the chosen language.
- [Mac] A single icon on the menu bar that changes with the typing mode: V (Vietnamese), P (Pāli), E (off, type English). In password fields and command-line windows (Terminal, iTerm…) typing has no marks.
- [Mac] The "Other keyboards" page detects the Vietnamese input methods built into macOS and Vietnamese typing programs running in the background (OpenKey, EVKey, GoTiengViet…); press Turn off to remove them from the input source list or quit the program. Nothing is deleted; Turn back on restores them.
- Interface refinements.

### 0.3.34
- Fixed the character set list in the tray menu: the two NCR items lost the "&" at the start of the code (showing `#7879;` instead of `&#7879;`). They now display correctly.
- The character set list has icons and group labels to tell them apart: Unicode, old fonts (TCVN3, VNI, VPS, VISCII, CP 1258), plain text (VIQR, NCR).
- Added a mode that records troubleshooting information for the Chrome address bar in private windows (only when troubleshooting is on; typing is not changed), so later versions can turn off diacritics there more accurately.
- Interface refinements.

### 0.3.32
- New "Auto-off diacritics" page in Settings: turn each place on or off separately: password fields, web address bar, command-line windows, email and number fields. Anyone used to typing Vietnamese search words in the address bar can turn that item off to type marks there again.
- Interface refinements.

### 0.3.31
- ṅ is now typed with right Alt + k (instead of right Alt + g, because Alt + g clashes with Google's shortcut for Gemini). The other letters are unchanged.
- The items in Settings have an ⓘ mark: hover over it to see typing guidance (Telex, VNI, VIQR, character sets, Pāli).
- The Pāli and Sanskrit page has a full Velthuis table.
- Interface refinements.

### 0.3.30
- Fixed typing Pāli and Sanskrit with right Alt + letter (ā ī ū ṃ ṇ ṅ ñ ṭ ḍ ḷ ṣ ś ṛ ḥ), including in the middle of a word.
- Pāli mode (Velthuis): a dot can be typed at the start of a word (.t → ṭ, .thaana → ṭhāna).

### 0.3.29
- Diacritics turn off by themselves in password fields, the browser address bar, command-line windows (Command Prompt, PowerShell, Windows Terminal…), email and number fields: each key gives its own letter. Leaving the field restores normal typing; the tray icon shows the off state meanwhile.

### 0.3.22
- Fixed the TCVN3 character set: the letter ã no longer appears as a dot in Word.

### 0.3.21
- After installing or updating, the installer reminds you to restart the computer so the new input method works in every app.
- Installing over an old version is cleaner: the old version is fully removed before the new one is installed.
- Interface refinements.

### 0.3.20
- The character set can be chosen (Input method page, Character set): precomposed Unicode, combining Unicode, TCVN3 (ABC), VNI Windows, VPS, VISCII, VIQR, Windows CP 1258, NCR, for continuing old documents in fonts such as .VnTime, VNI-Times… Pāli letters are still output as Unicode.
- The character set can be changed from the right-click menu of the DhammaKey icon in the system tray.
- Interface refinements.

### 0.3.19
- When it cannot check for a new version, DhammaKey states the reason clearly: no network, no new version on the server yet, or wrong information on the server.
- Interface refinements.

### 0.3.18
- Safer updates: the installer is downloaded over HTTPS and its SHA-256 code is always checked before it runs.
- Interface refinements.

### 0.3.12 – 0.3.16
- Interface refinements.

### 0.3.11
- Fixed the control panel of versions 0.3.9 and 0.3.10, which could not be built.

### 0.3.7 – 0.3.10
- Interface refinements.

### 0.3.6
- New switch **Start DhammaKey with Windows** (Input method page, on by default): DhammaKey stays the default input method after a restart. Turning it off returns to the previous input method.
- Uninstalling DhammaKey returns Windows to its previous default input method.

### 0.3.3 – 0.3.5
- Interface refinements.

### 0.3.2
- The letter on the system tray icon can be Latin (V, P) or native (Vi, Pā).
- Interface refinements.

### 0.3.0 – 0.3.1
- Control panel: choose the input method, shortcuts, and the Light, Dark and Classic looks.
- Checks for and installs new versions; sends feedback.
- Detects another Vietnamese input method running at the same time and offers to turn it off, so letters are not transformed twice.

### 0.2.0
- Vietnamese typing (Telex, VNI, VIQR) and Pāli, Sanskrit (right Alt key, Velthuis mode) in every Windows app.
