/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

// DhammaKey Installer - trình cài 6 trang cho macOS (ngôn ngữ, giới thiệu, điều khoản, chọn kiểu gõ
// mặc định, hỏi tắt bộ gõ khác, tiến trình). Thay thế Cai-dat.command cho người dùng thường; dòng lệnh
// vẫn còn trong .dmg để dùng khi cần. CHƯA THỬ TRÊN MÁY THẬT — viết theo quy ước CLAUDE.md của kho.
#import <Cocoa/Cocoa.h>
#import <Carbon/Carbon.h>
#include "dhammakey.h"
#include "MacConflict.h"
#include <vector>
#include <string>
#include "dhammakey_ui_language.h"

static NSString* const kSuite = @"org.dhammaware.dhammakey";
static const int kPageCount = 6;

// ---- Văn bản hai ngôn ngữ (đơn giản: hàm trả chuỗi theo cờ isEnglish) ----
// Ngôn ngữ trình cài: 0 = Tiếng Việt, 1 = English, 2 = 中文 (giản thể). Bản Hoa tra theo câu tiếng Anh.
static NSString* T(int lang, NSString* vi, NSString* enS) {
    if (lang == 0) return vi;
    if (lang == 1) return enS;
    static NSDictionary<NSString*, NSString*>* zh = @{
        @"Cancel": @"取消",
        @"Back": @"上一步",
        @"Step %d/%d": @"步骤 %d/%d",
        @"Next": @"下一步",
        @"Choose a language": @"选择语言",
        @"A multi-language keyboard: Vietnamese (Telex, VNI, VIQR) and romanized Pāli/Sanskrit (Option + letter, or Velthuis). This installer adds DhammaKey to macOS Input Sources.": @"多语言输入法：越南语（Telex、VNI、VIQR）以及拉丁转写的巴利语/梵语（Option + 字母，或 Velthuis）。本安装程序会将 DhammaKey 添加到 macOS 的输入法列表。",
        @"License": @"使用条款",
        @"I agree to the license above": @"我同意上述条款",
        @"Will install to: ~/Library/Input Methods (keyboard) and ~/Applications (Control Panel)": @"安装位置：~/Library/Input Methods（输入法）和 ~/Applications（控制面板）",
        @"DhammaKey — PolyForm Noncommercial License 1.0.0.\nNoncommercial software, developed by DhammaWare and shared for noncommercial use.\nSee the full terms at dhammaware.org.": @"DhammaKey — PolyForm Noncommercial License 1.0.0。\n非营利软件，由 DhammaWare 开发，供非商业用途分享。\n完整条款见 dhammaware.org。",
        @"Choose the default typing method": @"选择默认输入方式",
        @"You can change this later in the DhammaKey control panel.": @"以后可在 DhammaKey 控制面板中更改。",
        @"Other Vietnamese input methods": @"其他越南语输入法",
        @"No other Vietnamese input method was detected.": @"未发现其他越南语输入法。",
        @" (app)": @"（程序）",
        @"This Mac has the following Vietnamese input methods/apps, which may conflict with DhammaKey:": @"本机有以下越南语输入法或程序，可能与 DhammaKey 冲突：",
        @"Turn these off (recommended)": @"关闭以上项目（建议）",
        @"Nothing is deleted — this only disables the input source or quits the running app. A Restore button is available later in the control panel.": @"不会删除任何内容，只是停用输入源或退出正在运行的程序。控制面板中有“重新开启”按钮。",
        @"Close": @"关闭",
        @"Installing…": @"正在安装…",
        @"Error copying files: %@": @"复制文件时出错：%@",
        @"Files copied, but some input sources could not be turned off.": @"文件已复制，但有输入源未能关闭。",
        @"Installation complete.": @"安装完成。",
        @"Could not turn off: %@. Remove them in System Settings → Keyboard → Input Sources (or use the button below).": @"未能关闭：%@。请在系统设置 → 键盘 → 输入法中移除（或点击下方按钮）。",
        @"If DhammaKey does not appear under System Settings → Keyboard → Input Sources, log out and back in, then add it manually.": @"如果系统设置 → 键盘 → 输入法中没有显示 DhammaKey，请注销后重新登录，再手动添加。",
        @"Open Keyboard Settings…": @"打开键盘设置…",
        @"Cancel installation?": @"要取消安装吗？",
        @"Cancel installation": @"取消安装",
        @"Continue": @"继续",
    };
    return zh[enS] ?: enS;
}

@interface DKInstaller : NSObject <NSApplicationDelegate, NSWindowDelegate>
@end

@implementation DKInstaller {
    NSWindow* window_;
    NSView* content_;
    NSButton* backBtn_;
    NSButton* nextBtn_;
    NSButton* cancelBtn_;
    NSTextField* stepLabel_;
    int page_;
    int lang_;
    BOOL langPicked_;
    BOOL agreed_;
    int method_;
    BOOL disableConflicts_;
    std::vector<macconflict::Item> conflicts_;
    BOOL conflictsScanned_;
    NSProgressIndicator* spinner_;
    NSTextField* progressLabel_;
    BOOL installDone_;
    BOOL installFailed_;
    NSMutableArray<NSString*>* leftover_;  // nguồn nhập còn sót sau khi tắt (trang cuối báo cho người dùng)
}

// ---- Tiện ích dựng giao diện (frame cố định, không autolayout, cho đơn giản và chắc chắn) ----
- (NSTextField*)labelWithFrame:(NSRect)f text:(NSString*)s bold:(BOOL)bold size:(CGFloat)size {
    NSTextField* t = [[NSTextField alloc] initWithFrame:f];
    t.stringValue = s ?: @"";
    t.editable = NO; t.bezeled = NO; t.drawsBackground = NO; t.selectable = NO;
    t.font = bold ? [NSFont boldSystemFontOfSize:size] : [NSFont systemFontOfSize:size];
    t.lineBreakMode = NSLineBreakByWordWrapping;
    t.maximumNumberOfLines = 0;
    return t;
}

- (void)applicationDidFinishLaunching:(NSNotification*)n {
    (void)n;
    NSString* pref = [[NSLocale preferredLanguages] firstObject] ?: @"";
    // Trang này mới có Việt, Anh, Hoa giản thể: ngôn ngữ khác hiện tiếng Anh. Chỉ ghi UiLang khi người dùng tự bấm chọn.
    const bool inVietnam = [[[NSLocale currentLocale] objectForKey:NSLocaleCountryCode] isEqualToString:@"VN"]
        || dkZoneInVietnam([NSTimeZone localTimeZone].name.UTF8String);
    const int detected = dkUiLangForSystemTag(pref.UTF8String, inVietnam);
    lang_ = detected == 0 ? 0 : detected == 2 || detected == 7 ? 2 : 1;
    langPicked_ = NO;
    method_ = DK_METHOD_TELEX;
    agreed_ = NO;
    disableConflicts_ = YES;
    conflictsScanned_ = NO;
    page_ = 0;

    NSRect frame = NSMakeRect(0, 0, 560, 440);
    window_ = [[NSWindow alloc] initWithContentRect:frame
        styleMask:(NSWindowStyleMaskTitled | NSWindowStyleMaskClosable)
        backing:NSBackingStoreBuffered defer:NO];
    window_.title = @"DhammaKey";
    window_.delegate = self;
    [window_ center];

    NSView* root = [[NSView alloc] initWithFrame:frame];
    window_.contentView = root;

    content_ = [[NSView alloc] initWithFrame:NSMakeRect(24, 64, 512, 340)];
    [root addSubview:content_];

    stepLabel_ = [self labelWithFrame:NSMakeRect(24, 410, 512, 20) text:@"" bold:NO size:11];
    stepLabel_.textColor = [NSColor secondaryLabelColor];
    [root addSubview:stepLabel_];

    cancelBtn_ = [[NSButton alloc] initWithFrame:NSMakeRect(24, 16, 100, 32)];
    cancelBtn_.title = T(lang_, @"Hủy", @"Cancel");
    cancelBtn_.bezelStyle = NSBezelStyleRounded;
    cancelBtn_.target = self; cancelBtn_.action = @selector(onCancel:);
    [root addSubview:cancelBtn_];

    backBtn_ = [[NSButton alloc] initWithFrame:NSMakeRect(316, 16, 100, 32)];
    backBtn_.title = T(lang_, @"Quay lại", @"Back");
    backBtn_.bezelStyle = NSBezelStyleRounded;
    backBtn_.target = self; backBtn_.action = @selector(onBack:);
    [root addSubview:backBtn_];

    nextBtn_ = [[NSButton alloc] initWithFrame:NSMakeRect(424, 16, 112, 32)];
    nextBtn_.bezelStyle = NSBezelStyleRounded;
    nextBtn_.keyEquivalent = @"\r";
    nextBtn_.target = self; nextBtn_.action = @selector(onNext:);
    [root addSubview:nextBtn_];

    [window_ makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
    [self renderPage];
}

- (void)clearContent {
    for (NSView* v in [content_.subviews copy]) [v removeFromSuperview];
}

- (void)renderPage {
    [self clearContent];
    stepLabel_.stringValue = [NSString stringWithFormat:T(lang_, @"Bước %d/%d", @"Step %d/%d"), page_ + 1, kPageCount];
    backBtn_.enabled = (page_ > 0 && page_ < kPageCount - 1);
    cancelBtn_.hidden = (page_ == kPageCount - 1);

    switch (page_) {
        case 0: [self buildPageLanguage]; break;
        case 1: [self buildPageIntro]; break;
        case 2: [self buildPageLicense]; break;
        case 3: [self buildPageMethod]; break;
        case 4: [self buildPageConflicts]; break;
        case 5: [self buildPageProgress]; break;
    }
}

// ---- Trang 1: Ngôn ngữ ----
- (void)buildPageLanguage {
    nextBtn_.title = T(lang_, @"Tiếp theo", @"Next"); nextBtn_.enabled = YES;
    [content_ addSubview:[self labelWithFrame:NSMakeRect(0, 290, 512, 30)
        text:T(lang_, @"Chọn ngôn ngữ", @"Choose a language") bold:YES size:18]];
    NSButton* vi = [[NSButton alloc] initWithFrame:NSMakeRect(0, 240, 300, 24)];
    vi.buttonType = NSButtonTypeRadio; vi.title = @"Tiếng Việt";
    vi.state = lang_ == 0 ? NSControlStateValueOn : NSControlStateValueOff;
    vi.target = self; vi.action = @selector(onPickVi:);
    NSButton* en = [[NSButton alloc] initWithFrame:NSMakeRect(0, 210, 300, 24)];
    en.buttonType = NSButtonTypeRadio; en.title = @"English";
    en.state = lang_ == 1 ? NSControlStateValueOn : NSControlStateValueOff;
    en.target = self; en.action = @selector(onPickEn:);
    NSButton* zh = [[NSButton alloc] initWithFrame:NSMakeRect(0, 180, 300, 24)];
    zh.buttonType = NSButtonTypeRadio; zh.title = @"中文";
    zh.state = lang_ == 2 ? NSControlStateValueOn : NSControlStateValueOff;
    zh.target = self; zh.action = @selector(onPickZh:);
    [content_ addSubview:vi]; [content_ addSubview:en]; [content_ addSubview:zh];
}
- (void)onPickVi:(id)sender { (void)sender; lang_ = 0; langPicked_ = YES; [self renderPage]; }
- (void)onPickEn:(id)sender { (void)sender; lang_ = 1; langPicked_ = YES; [self renderPage]; }
- (void)onPickZh:(id)sender { (void)sender; lang_ = 2; langPicked_ = YES; [self renderPage]; }

// ---- Trang 2: Giới thiệu ----
- (void)buildPageIntro {
    nextBtn_.title = T(lang_, @"Tiếp theo", @"Next"); nextBtn_.enabled = YES;
    NSImage* icon = [NSApp applicationIconImage];
    if (icon) {
        NSImageView* iv = [[NSImageView alloc] initWithFrame:NSMakeRect(206, 230, 100, 100)];
        iv.image = icon;
        [content_ addSubview:iv];
    }
    [content_ addSubview:[self labelWithFrame:NSMakeRect(0, 190, 512, 30) text:@"DhammaKey" bold:YES size:20]];
    NSString* body = T(lang_,
        @"Bộ gõ đa ngôn ngữ: tiếng Việt (Telex, VNI, VIQR) và chữ Latin hoá Pāli/Sanskrit "
         "(Option + chữ, hoặc Velthuis). Trình cài này sẽ đưa DhammaKey vào danh sách Nguồn nhập của macOS.",
        @"A multi-language keyboard: Vietnamese (Telex, VNI, VIQR) and romanized Pāli/Sanskrit "
         "(Option + letter, or Velthuis). This installer adds DhammaKey to macOS Input Sources.");
    NSTextField* t = [self labelWithFrame:NSMakeRect(40, 100, 432, 80) text:body bold:NO size:13];
    t.alignment = NSTextAlignmentCenter;
    [content_ addSubview:t];
}

// ---- Trang 3: Điều khoản + thư mục cài ----
- (void)buildPageLicense {
    nextBtn_.title = T(lang_, @"Tiếp theo", @"Next"); nextBtn_.enabled = agreed_;
    [content_ addSubview:[self labelWithFrame:NSMakeRect(0, 310, 512, 24)
        text:T(lang_, @"Điều khoản sử dụng", @"License") bold:YES size:16]];

    NSScrollView* sv = [[NSScrollView alloc] initWithFrame:NSMakeRect(0, 90, 512, 210)];
    sv.hasVerticalScroller = YES; sv.borderType = NSBezelBorder;
    NSTextView* tv = [[NSTextView alloc] initWithFrame:NSMakeRect(0, 0, 512, 210)];
    tv.editable = NO;
    tv.string = [self licenseText];
    tv.font = [NSFont systemFontOfSize:12];
    sv.documentView = tv;
    [content_ addSubview:sv];

    NSButton* chk = [[NSButton alloc] initWithFrame:NSMakeRect(0, 56, 460, 24)];
    chk.buttonType = NSButtonTypeSwitch;
    chk.title = T(lang_, @"Tôi đồng ý với điều khoản trên", @"I agree to the license above");
    chk.state = agreed_ ? NSControlStateValueOn : NSControlStateValueOff;
    chk.target = self; chk.action = @selector(onToggleAgree:);
    [content_ addSubview:chk];

    NSString* dest = T(lang_,
        @"Sẽ cài vào: ~/Library/Input Methods (bộ gõ) và ~/Applications (Bảng điều khiển)",
        @"Will install to: ~/Library/Input Methods (keyboard) and ~/Applications (Control Panel)");
    [content_ addSubview:[self labelWithFrame:NSMakeRect(0, 24, 512, 18) text:dest bold:NO size:11]];
}
- (NSString*)licenseText {
    NSString* dir = [[NSBundle mainBundle].bundleURL URLByDeletingLastPathComponent].path;
    NSString* name = lang_ == 0 ? @"LICENSE.vi.md" : @"LICENSE";
    NSString* p = [dir stringByAppendingPathComponent:name];
    NSString* s = [NSString stringWithContentsOfFile:p encoding:NSUTF8StringEncoding error:nil];
    if (s.length) return s;
    return T(lang_,
        @"DhammaKey — giấy phép PolyForm Noncommercial 1.0.0.\n"
         "Phần mềm phi lợi nhuận, do DhammaWare phát triển và chia sẻ cho mục đích phi thương mại.\n"
         "Xem đầy đủ điều khoản tại dhammaware.org.",
        @"DhammaKey — PolyForm Noncommercial License 1.0.0.\n"
         "Noncommercial software, developed by DhammaWare and shared for noncommercial use.\n"
         "See the full terms at dhammaware.org.");
}
- (void)onToggleAgree:(id)sender {
    agreed_ = ((NSButton*)sender).state == NSControlStateValueOn;
    nextBtn_.enabled = agreed_;
}

// ---- Trang 4: Kiểu gõ mặc định ----
- (void)buildPageMethod {
    nextBtn_.title = T(lang_, @"Tiếp theo", @"Next"); nextBtn_.enabled = YES;
    [content_ addSubview:[self labelWithFrame:NSMakeRect(0, 310, 512, 24)
        text:T(lang_, @"Chọn kiểu gõ mặc định", @"Choose the default typing method") bold:YES size:16]];
    struct { NSString* t; int m; } rows[] = {
        {@"Telex", DK_METHOD_TELEX}, {@"VNI", DK_METHOD_VNI}, {@"VIQR", DK_METHOD_VIQR}};
    CGFloat y = 260;
    for (auto& r : rows) {
        NSButton* b = [[NSButton alloc] initWithFrame:NSMakeRect(0, y, 300, 24)];
        b.buttonType = NSButtonTypeRadio; b.title = r.t; b.tag = r.m;
        b.state = (method_ == r.m) ? NSControlStateValueOn : NSControlStateValueOff;
        b.target = self; b.action = @selector(onPickMethod:);
        [content_ addSubview:b];
        y -= 32;
    }
    NSString* note = T(lang_, @"Có thể đổi lại sau trong Bảng điều khiển DhammaKey.",
                                     @"You can change this later in the DhammaKey control panel.");
    [content_ addSubview:[self labelWithFrame:NSMakeRect(0, y - 8, 460, 18) text:note bold:NO size:11]];
}
- (void)onPickMethod:(id)sender { method_ = (int)((NSButton*)sender).tag; }

// ---- Trang 5: Hỏi tắt bộ gõ khác ----
- (void)buildPageConflicts {
    nextBtn_.title = T(lang_, @"Tiếp theo", @"Next"); nextBtn_.enabled = YES;
    if (!conflictsScanned_) { conflicts_ = macconflict::Find(); conflictsScanned_ = YES; }
    [content_ addSubview:[self labelWithFrame:NSMakeRect(0, 310, 512, 24)
        text:T(lang_, @"Bộ gõ tiếng Việt khác", @"Other Vietnamese input methods") bold:YES size:16]];
    if (conflicts_.empty()) {
        [content_ addSubview:[self labelWithFrame:NSMakeRect(0, 260, 460, 40)
            text:T(lang_, @"Không phát hiện bộ gõ tiếng Việt khác trên máy.",
                                @"No other Vietnamese input method was detected.") bold:NO size:13]];
        disableConflicts_ = NO;
        return;
    }
    NSMutableString* list = [NSMutableString string];
    for (auto& it : conflicts_) {
        NSString* name = [NSString stringWithUTF8String:it.name.c_str()] ?: @"?";
        NSString* suffix = it.app ? T(lang_, @" (chương trình)", @" (app)") : @"";
        [list appendFormat:@"• %@%@\n", name, suffix];
    }
    NSString* intro = T(lang_,
        @"Máy đang có các bộ gõ/chương trình tiếng Việt sau, có thể xung đột với DhammaKey:",
        @"This Mac has the following Vietnamese input methods/apps, which may conflict with DhammaKey:");
    [content_ addSubview:[self labelWithFrame:NSMakeRect(0, 282, 512, 20) text:intro bold:NO size:12]];
    NSScrollView* sv = [[NSScrollView alloc] initWithFrame:NSMakeRect(0, 110, 512, 160)];
    sv.hasVerticalScroller = YES; sv.borderType = NSBezelBorder;
    NSTextView* tv = [[NSTextView alloc] initWithFrame:NSMakeRect(0, 0, 512, 160)];
    tv.editable = NO; tv.string = list; tv.font = [NSFont systemFontOfSize:12];
    sv.documentView = tv;
    [content_ addSubview:sv];
    NSButton* chk = [[NSButton alloc] initWithFrame:NSMakeRect(0, 70, 460, 24)];
    chk.buttonType = NSButtonTypeSwitch;
    chk.title = T(lang_, @"Tắt các mục trên (khuyến nghị)", @"Turn these off (recommended)");
    chk.state = disableConflicts_ ? NSControlStateValueOn : NSControlStateValueOff;
    chk.target = self; chk.action = @selector(onToggleConflict:);
    [content_ addSubview:chk];
    NSString* note = T(lang_,
        @"Không xoá — chỉ tắt nguồn nhập hoặc thoát chương trình đang chạy. Có nút Bật lại trong Bảng điều khiển.",
        @"Nothing is deleted — this only disables the input source or quits the running app. "
         "A Restore button is available later in the control panel.");
    [content_ addSubview:[self labelWithFrame:NSMakeRect(0, 40, 460, 30) text:note bold:NO size:11]];
}
- (void)onToggleConflict:(id)sender {
    disableConflicts_ = ((NSButton*)sender).state == NSControlStateValueOn;
}

// ---- Trang 6: Tiến trình ----
- (void)buildPageProgress {
    backBtn_.enabled = NO;
    nextBtn_.title = T(lang_, @"Đóng", @"Close");
    nextBtn_.enabled = NO;
    spinner_ = [[NSProgressIndicator alloc] initWithFrame:NSMakeRect(236, 220, 40, 40)];
    spinner_.style = NSProgressIndicatorStyleSpinning;
    [spinner_ startAnimation:nil];
    [content_ addSubview:spinner_];
    progressLabel_ = [self labelWithFrame:NSMakeRect(0, 170, 512, 24)
        text:T(lang_, @"Đang cài đặt…", @"Installing…") bold:NO size:13];
    progressLabel_.alignment = NSTextAlignmentCenter;
    [content_ addSubview:progressLabel_];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(0.2 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        [self runInstall];
    });
}

// Gỡ cờ cách ly com.apple.quarantine khỏi bản chép (đệ quy). QUAN TRỌNG: NSFileManager
// copyItemAtPath: chép luôn thuộc tính mở rộng, nên nếu không gỡ, bản chép vào
// ~/Library/Input Methods vẫn còn bị đánh dấu "tải từ mạng" — và macOS từ chối tự chạy nó
// khi dùng làm bộ gõ (hộp thoại "không thể mở vì không xác minh được nhà phát triển"), dẫn tới
// GÕ KHÔNG ĐƯỢC GÌ NỮA (không có tiến trình bộ gõ nào chạy để xử lý phím). Trình cài tự chạy được
// là vì người dùng đã cho phép mở nó một lần (chuột phải → Mở); thao tác đó không tự gỡ cờ này
// khỏi những tệp trình cài TẠO RA sau đó, nên phải gỡ thủ công ở đây.
- (void)clearQuarantine:(NSString*)path {
    NSTask* t = [[NSTask alloc] init];
    t.launchPath = @"/usr/bin/xattr";
    t.arguments = @[@"-dr", @"com.apple.quarantine", path];
    @try { [t launch]; [t waitUntilExit]; } @catch (...) {}
}

- (BOOL)copyBundleNamed:(NSString*)name toDir:(NSString*)destDir error:(NSString**)err {
    NSFileManager* fm = [NSFileManager defaultManager];
    NSString* srcDir = [[NSBundle mainBundle].bundleURL URLByDeletingLastPathComponent].path;
    NSString* src = [srcDir stringByAppendingPathComponent:name];
    if (![fm fileExistsAtPath:src]) return YES;  // không có trong gói này (vd. Bảng điều khiển ở bản arm64 lỗi) — bỏ qua
    [fm createDirectoryAtPath:destDir withIntermediateDirectories:YES attributes:nil error:nil];
    NSString* dst = [destDir stringByAppendingPathComponent:name];
    [fm removeItemAtPath:dst error:nil];
    NSError* e = nil;
    if (![fm copyItemAtPath:src toPath:dst error:&e]) {
        if (err) *err = e.localizedDescription;
        return NO;
    }
    [self clearQuarantine:dst];
    return YES;
}

- (void)runInstall {
    // Đã có bản trước (xét trước khi chép đè): giữ tiếng Việt nếu người dùng chưa tự chọn ngôn ngữ
    NSFileManager* old = [NSFileManager defaultManager];
    const BOOL upgrading = [old fileExistsAtPath:[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Input Methods/DhammaKey.app"]]
        || [old fileExistsAtPath:@"/Library/Input Methods/DhammaKey.app"];
    // Thoát tiến trình cũ trước khi chép đè (giống Cai-dat.command). Dùng -x (tên khớp HẲN) cho
    // "DhammaKey" để không khớp luôn tiến trình "DhammaKey Installer" đang chạy (chính mình).
    for (NSArray* cmd in @[@[@"-x", @"DhammaKey"], @[@"-f", @"DhammaKey Settings"]]) {
        NSTask* t = [[NSTask alloc] init];
        t.launchPath = @"/usr/bin/pkill";
        t.arguments = cmd;
        @try { [t launch]; [t waitUntilExit]; } @catch (...) {}
    }

    NSString* err = nil;
    BOOL ok1 = [self copyBundleNamed:@"DhammaKey.app"
        toDir:[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Input Methods"] error:&err];
    BOOL ok2 = ok1 ? [self copyBundleNamed:@"DhammaKey Settings.app"
        toDir:[NSHomeDirectory() stringByAppendingPathComponent:@"Applications"] error:&err] : NO;

    if (!ok1 || !ok2) {
        installFailed_ = YES;
        progressLabel_.stringValue = [NSString stringWithFormat:
            T(lang_, @"Lỗi khi chép tệp: %@", @"Error copying files: %@"), err ?: @"?"];
        [spinner_ stopAnimation:nil];
        nextBtn_.title = T(lang_, @"Đóng", @"Close");
        nextBtn_.enabled = YES;
        return;
    }

    // Ghi kiểu gõ mặc định và ngôn ngữ giao diện đã chọn
    NSUserDefaults* d = [[NSUserDefaults alloc] initWithSuiteName:kSuite];
    [d setInteger:method_ forKey:@"Method"];
    [d setInteger:method_ forKey:@"LastVietMethod"];
    if (langPicked_) [d setInteger:lang_ forKey:@"UiLang"];
    else if (upgrading && ![d objectForKey:@"UiLang"]) [d setInteger:0 forKey:@"UiLang"];
    [d synchronize];

    // Đăng ký bộ gõ với macOS để không phải đăng xuất/đăng nhập mới thấy (TISRegisterInputSource — cách
    // nhiều bộ gõ tiếng Việt khác dùng). CHƯA THỬ: nếu không hiệu quả, vẫn còn hướng dẫn thủ công bên dưới.
    NSURL* kbURL = [NSURL fileURLWithPath:
        [[NSHomeDirectory() stringByAppendingPathComponent:@"Library/Input Methods"]
            stringByAppendingPathComponent:@"DhammaKey.app"]];
    TISRegisterInputSource((__bridge CFURLRef)kbURL);
    // Đăng ký chưa phải là bật: phải bật DhammaKey trước, nếu không macOS không chọn được nó để chuyển khỏi
    // nguồn Telex của Apple, và lệnh tắt bên dưới có thể thất bại âm thầm (đây là nguyên nhân Telex vẫn còn).
    macconflict::EnableDhammaKey();

    macconflict::Result cr;
    if (disableConflicts_ && !conflicts_.empty()) {
        cr = macconflict::DisableAll();
    }
    // Ghi lại những gì còn sót để báo cho người dùng ở trang cuối (không báo "xong" khi chưa tắt được)
    leftover_ = [NSMutableArray array];
    for (const std::string& s : cr.failed)
        [leftover_ addObject:[NSString stringWithUTF8String:s.c_str()] ?: @"?"];

    installDone_ = YES;
    [spinner_ stopAnimation:nil];
    spinner_.hidden = YES;
    BOOL leftovers = leftover_.count > 0;
    progressLabel_.stringValue = leftovers
        ? T(lang_, @"Đã chép xong, nhưng còn nguồn nhập chưa tắt được.", @"Files copied, but some input sources could not be turned off.")
        : T(lang_, @"Đã cài xong.", @"Installation complete.");
    if (leftovers) {
        NSString* list = [leftover_ componentsJoinedByString:@", "];
        NSString* warn = [NSString stringWithFormat:T(lang_,
            @"Chưa tắt được: %@. Hãy bỏ chúng ở Cài đặt hệ thống → Bàn phím → Nguồn nhập (hoặc bấm nút bên dưới).",
            @"Could not turn off: %@. Remove them in System Settings → Keyboard → Input Sources (or use the button below)."), list];
        NSTextField* w = [self labelWithFrame:NSMakeRect(20, 178, 472, 44) text:warn bold:YES size:12];
        w.alignment = NSTextAlignmentCenter;
        [content_ addSubview:w];
    }
    NSString* tail = T(lang_,
        @"Nếu DhammaKey chưa hiện trong Cài đặt hệ thống → Bàn phím → Nguồn nhập, "
         "hãy đăng xuất rồi đăng nhập lại, sau đó thêm thủ công.",
        @"If DhammaKey does not appear under System Settings → Keyboard → Input Sources, "
         "log out and back in, then add it manually.");
    NSTextField* t = [self labelWithFrame:NSMakeRect(20, 120, 472, 50) text:tail bold:NO size:12];
    t.alignment = NSTextAlignmentCenter;
    [content_ addSubview:t];
    NSButton* openPrefs = [[NSButton alloc] initWithFrame:NSMakeRect(156, 90, 200, 28)];
    openPrefs.title = T(lang_, @"Mở Cài đặt Bàn phím…", @"Open Keyboard Settings…");
    openPrefs.bezelStyle = NSBezelStyleRounded;
    openPrefs.target = self; openPrefs.action = @selector(onOpenKeyboardPrefs:);
    [content_ addSubview:openPrefs];
    nextBtn_.enabled = YES;
}

- (void)onOpenKeyboardPrefs:(id)sender {
    (void)sender;
    NSURL* u = [NSURL URLWithString:@"x-apple.systempreferences:com.apple.preference.keyboard?InputSources"];
    [[NSWorkspace sharedWorkspace] openURL:u];
}

// ---- Điều hướng ----
- (void)onBack:(id)sender {
    (void)sender;
    if (page_ > 0) { page_--; [self renderPage]; }
}
- (void)onNext:(id)sender {
    (void)sender;
    if (page_ == kPageCount - 1) { [NSApp terminate:nil]; return; }
    page_++;
    [self renderPage];
}
- (void)onCancel:(id)sender {
    (void)sender;
    if (installDone_) { [NSApp terminate:nil]; return; }
    NSAlert* a = [[NSAlert alloc] init];
    a.messageText = T(lang_, @"Huỷ cài đặt?", @"Cancel installation?");
    [a addButtonWithTitle:T(lang_, @"Huỷ cài đặt", @"Cancel installation")];
    [a addButtonWithTitle:T(lang_, @"Tiếp tục", @"Continue")];
    if ([a runModal] == NSAlertFirstButtonReturn) [NSApp terminate:nil];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app { (void)app; return YES; }

// Bấm nút đỏ đóng cửa sổ: hỏi như nút Hủy, trừ khi đã cài xong
- (BOOL)windowShouldClose:(NSWindow*)sender {
    (void)sender;
    if (installDone_ || page_ == 0) return YES;
    NSAlert* a = [[NSAlert alloc] init];
    a.messageText = T(lang_, @"Huỷ cài đặt?", @"Cancel installation?");
    [a addButtonWithTitle:T(lang_, @"Huỷ cài đặt", @"Cancel installation")];
    [a addButtonWithTitle:T(lang_, @"Tiếp tục", @"Continue")];
    return [a runModal] == NSAlertFirstButtonReturn;
}

@end

int main(int argc, const char* argv[]) {
    (void)argc; (void)argv;
    @autoreleasepool {
        NSApplication* app = [NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        DKInstaller* delegate = [[DKInstaller alloc] init];
        app.delegate = delegate;
        [app run];
    }
    return 0;
}
