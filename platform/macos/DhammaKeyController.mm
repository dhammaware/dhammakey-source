/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

// DhammaKeyController.mm - điều khiển gõ: nhận phím từ IMKit, đưa vào lõi dkcore, trả chữ đang soạn/chốt.
// Tương ứng platform/windows/TextService.cpp. Quy ước giống bản Windows:
//   - đang soạn: mọi phím đều xử lý trọn (chốt từ rồi chèn ký tự / gửi lại phím);
//   - Option phải + chữ = AltGr (DK_FLAG_ALTGR) ra chữ Pāli theo kDkPaliAltKeys;
//   - Control + Shift + Cách xoay vòng Việt → Pāli → Anh; Control + ` bật/tắt kiểu đang gõ; Control + Shift + P bật/tắt Pāli Velthuis;
//   - ô mật khẩu (Secure Input): phím đi thẳng, không gõ dấu.
#import <Cocoa/Cocoa.h>
#import <InputMethodKit/InputMethodKit.h>
#import <Carbon/Carbon.h>   // IsSecureEventInputEnabled
#include "dhammakey.h"
#include "dk_core_shim.h"
#include "dhammakey_pali_keys.h"
#include "dhammakey_han.h"
#include "MacConflict.h"
#import "DKUiText.h"
#include "../../settings/lang/lang_all.h"
#include "dhammakey_ui_language.h"

// Chữ theo ngôn ngữ giao diện: ba ngôn ngữ đủ chữ, còn lại là Beta (thiếu thì tiếng Anh)
static NSString* PickText(int ui, NSString* vi, NSString* en, NSString* zh) {
    if (ui == 2) return zh;
    if (ui == 0) return vi;
    const char* t = dkExtraText(ui, en.UTF8String);
    return t ? [NSString stringWithUTF8String:t] : en;
}

static NSString* const kSuite = @"org.dhammaware.dhammakey";

@interface DhammaKeyController : IMKInputController {
    dk_engine* eng_;
    int lastMethod_;
    int lastOn_;   // kiểu đang gõ trước khi chuyển sang Anh
    BOOL composing_;
    BOOL passwordGuard_;   // cài đặt PasswordGuard (mặc định bật)
    BOOL console_;         // ô gõ đang ở cửa sổ dòng lệnh và ConsoleGuard bật
    BOOL syncing_;         // đang tự chọn chế độ, bỏ qua setValue:forTag: do chính mình gây ra
    // Gõ tiếng Hoa (Pinyin, Beta): chỉ làm việc trong bộ nhớ, không học thói quen, không ghi gì
    BOOL hanOn_;
    BOOL hanAscii_;              // nhấn nhả Shift: tạm gõ tiếng Anh trong kiểu Hán
    NSTimeInterval shiftAt_;     // lúc Shift được nhấn một mình, 0: không chờ
}
- (int)method;
- (void)applyMethod:(int)m client:(id)sender;
- (void)toggleVietnamese;
@end

// Biểu tượng trên thanh menu = chế độ của nguồn nhập (Info.plist): Viet (V), Pali (P), Off (E).
// Đổi kiểu gõ thì chọn chế độ tương ứng, macOS tự đổi biểu tượng (đã chọn 22/11/2026: chỉ một biểu tượng).
static NSString* const kModeViet = @"org.dhammaware.inputmethod.DhammaKey.Viet";
static NSString* const kModePali = @"org.dhammaware.inputmethod.DhammaKey.Pali";
static NSString* const kModeOff  = @"org.dhammaware.inputmethod.DhammaKey.Off";
// Bảng chữ Hán nạp một lần cho cả tiến trình, chỉ khi người dùng đã bật thử nghiệm
static dk_han* gHan = nullptr;
static NSData* gHanData = nil;
static NSPanel* gHanPanel = nil;
static NSTextField* gHanLabel = nil;
static void HanHide(void) { [gHanPanel orderOut:nil]; }
// Popup báo đổi kiểu gõ (bản 24), xem cuối file.
static void DkHudShow(int method, id client);
// Nhật ký chẩn đoán chế độ (tạm, bản dựng 5): /tmp/dhammakey-mode.log. Xoá khi biểu tượng V/P/E chạy ổn.
static void DkLog(NSString* fmt, ...) NS_FORMAT_FUNCTION(1,2);
static void DkLog(NSString* fmt, ...) {
    va_list ap; va_start(ap, fmt);
    NSString* msg = [[NSString alloc] initWithFormat:fmt arguments:ap];
    va_end(ap);
    NSDateFormatter* f = [NSDateFormatter new]; f.dateFormat = @"HH:mm:ss.SSS";
    NSString* line = [NSString stringWithFormat:@"%@ %@\n", [f stringFromDate:[NSDate date]], msg];
    FILE* fp = fopen("/tmp/dhammakey-mode.log", "a");
    if (fp) { fputs(line.UTF8String, fp); fclose(fp); }
}
static void DkLogSources() {
    NSDictionary* q = @{};
    CFArrayRef arr = TISCreateInputSourceList((__bridge CFDictionaryRef)q, true);
    if (!arr) return;
    for (CFIndex i = 0; i < CFArrayGetCount(arr); i++) {
        TISInputSourceRef src = (TISInputSourceRef)CFArrayGetValueAtIndex(arr, i);
        NSString* sid = (__bridge NSString*)TISGetInputSourceProperty(src, kTISPropertyInputSourceID);
        if (![sid hasPrefix:@"org.dhammaware"]) continue;
        CFBooleanRef en = (CFBooleanRef)TISGetInputSourceProperty(src, kTISPropertyInputSourceIsEnabled);
        CFBooleanRef sel = (CFBooleanRef)TISGetInputSourceProperty(src, kTISPropertyInputSourceIsSelectCapable);
        CFBooleanRef cur = (CFBooleanRef)TISGetInputSourceProperty(src, kTISPropertyInputSourceIsSelected);
        CFBooleanRef asc = (CFBooleanRef)TISGetInputSourceProperty(src, kTISPropertyInputSourceIsASCIICapable);
        NSString* name = (__bridge NSString*)TISGetInputSourceProperty(src, kTISPropertyLocalizedName);
        NSArray* langs = (__bridge NSArray*)TISGetInputSourceProperty(src, kTISPropertyInputSourceLanguages);
        NSURL* icon = (__bridge NSURL*)TISGetInputSourceProperty(src, kTISPropertyIconImageURL);
        NSString* modeId = (__bridge NSString*)TISGetInputSourceProperty(src, kTISPropertyInputModeID);
        DkLog(@"  nguon %@ enabled=%d selectCapable=%d selected=%d ascii=%d name=%@ langs=%@ modeID=%@ icon=%@", sid,
              en && CFBooleanGetValue(en), sel && CFBooleanGetValue(sel), cur && CFBooleanGetValue(cur),
              asc && CFBooleanGetValue(asc), name, [langs componentsJoinedByString:@","], modeId, icon.path.lastPathComponent);
    }
    CFRelease(arr);
}
static NSString* ModeFor(int m) {
    return m == DK_METHOD_OFF ? kModeOff : (m == DK_METHOD_PALI_VELTHUIS ? kModePali : kModeViet);
}

@implementation DhammaKeyController

static NSUserDefaults* Defs(void) { return [[NSUserDefaults alloc] initWithSuiteName:kSuite]; }
static int DefInt(NSUserDefaults* d, NSString* k, int def) {
    return [d objectForKey:k] ? (int)[d integerForKey:k] : def;
}

// Ngôn ngữ giao diện: đã tự chọn thì theo đó, chưa chọn thì theo ngôn ngữ máy
static int UiLangNow(NSUserDefaults* d) {
    const int v = DefInt(d, @"UiLang", -1);
    if (v >= 0) return v;
    const bool inVietnam = [[[NSLocale currentLocale] objectForKey:NSLocaleCountryCode] isEqualToString:@"VN"]
        || dkZoneInVietnam([NSTimeZone localTimeZone].name.UTF8String);
    for (NSString* tag in [NSLocale preferredLanguages]) {
        const int l = dkUiLangForSystemTag(tag.UTF8String, inVietnam);
        if (l >= 0) return l;
    }
    return kDkUiLangFallback;
}

- (instancetype)initWithServer:(IMKServer*)server delegate:(id)delegate client:(id)inputClient {
    self = [super initWithServer:server delegate:delegate client:inputClient];
    if (self) { eng_ = dk_engine_new(); composing_ = NO; syncing_ = NO; lastMethod_ = DK_METHOD_TELEX; hanOn_ = hanAscii_ = NO; shiftAt_ = 0; [self loadSettings]; }
    return self;
}

- (void)dealloc { if (eng_) dk_engine_free(eng_); }

- (void)loadSettings {
    NSUserDefaults* d = Defs();
    dk_set_option(eng_, DK_OPT_METHOD, DefInt(d, @"Method", DK_METHOD_TELEX));
    dk_set_option(eng_, DK_OPT_TONE_NEW_STYLE, DefInt(d, @"ToneNewStyle", 0));
    dk_set_option(eng_, DK_OPT_SPELL_CHECK, DefInt(d, @"SpellCheck", 1));
    dk_set_option(eng_, DK_OPT_W_TO_U, DefInt(d, @"WToU", 1));
    dk_set_option(eng_, DK_OPT_CHARSET, DefInt(d, @"Charset", DK_CHARSET_UNICODE));
    dk_set_option(eng_, DK_OPT_PALI_M_DOT_ABOVE, DefInt(d, @"PaliMDotAbove", 0));
    passwordGuard_ = DefInt(d, @"PasswordGuard", 1) != 0;
    // Kiểu Hán: lõi Việt không nhận số này nên giữ kiểu Việt cuối; việc gõ Hán do mô-đun Hán lo
    hanOn_ = DefInt(d, @"Method", DK_METHOD_TELEX) == DK_METHOD_HAN_PINYIN && [self hanAvailable];
    lastMethod_ = DefInt(d, @"LastVietMethod", DK_METHOD_TELEX);
    lastOn_ = DefInt(d, @"LastOnMethod", lastMethod_);
    if (!dk_method_is_viet(lastMethod_)) lastMethod_ = DK_METHOD_TELEX;
    if (DefInt(d, @"Method", DK_METHOD_TELEX) == DK_METHOD_HAN_PINYIN) dk_set_option(eng_, DK_OPT_METHOD, lastMethod_);
}

- (int)method { return hanOn_ ? DK_METHOD_HAN_PINYIN : dk_get_option(eng_, DK_OPT_METHOD); }

// ---- Gõ tiếng Hoa ----
- (BOOL)hanAvailable {
    NSUserDefaults* d = Defs();
    if (DefInt(d, @"HanBeta", 0) == 0) return NO;
    if (!gHan) {
        NSString* path = [[NSBundle mainBundle] pathForResource:@"han" ofType:@"bin"];
        gHanData = path ? [NSData dataWithContentsOfFile:path] : nil;
        if (gHanData) gHan = dk_han_open(gHanData.bytes, gHanData.length);
    }
    if (gHan) dk_han_set_option(gHan, DK_HAN_OPT_TRADITIONAL, DefInt(d, @"HanTraditional", 0) != 0);
    return gHan != nullptr;
}

- (BOOL)hanComposing { return hanOn_ && gHan && *dk_han_preedit(gHan) != '\0'; }

// Chữ pinyin đang soạn nằm ngay trong văn bản, bảng chọn chữ nằm dưới dòng đang gõ
- (void)hanRefresh:(id)sender {
    const char* pre = dk_han_preedit(gHan);
    [self showPreedit:pre client:sender];
    if (!*pre) { HanHide(); return; }
    NSMutableString* text = [NSMutableString stringWithString:@""];
    for (int i = 0; i < dk_han_candidate_count(gHan); ++i)
        [text appendFormat:@"%d %@   ", i + 1, [NSString stringWithUTF8String:dk_han_candidate(gHan, i)] ?: @""];
    if (dk_han_page_total(gHan) > 1) [text appendFormat:@" %d/%d", dk_han_page(gHan) + 1, dk_han_page_total(gHan)];
    if (!text.length) { HanHide(); return; }
    if (!gHanPanel) {
        gHanPanel = [[NSPanel alloc] initWithContentRect:NSMakeRect(0, 0, 100, 34)
                                               styleMask:(NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel)
                                                 backing:NSBackingStoreBuffered defer:NO];
        gHanPanel.level = NSPopUpMenuWindowLevel;
        gHanPanel.hasShadow = YES;
        gHanPanel.ignoresMouseEvents = YES;
        gHanPanel.releasedWhenClosed = NO;
        gHanPanel.hidesOnDeactivate = NO;
        gHanPanel.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorFullScreenAuxiliary;
        gHanPanel.backgroundColor = [NSColor windowBackgroundColor];
        gHanLabel = [NSTextField labelWithString:@""];
        gHanLabel.font = [NSFont systemFontOfSize:18];
        gHanLabel.textColor = [NSColor labelColor];
        [gHanPanel.contentView addSubview:gHanLabel];
    }
    gHanLabel.stringValue = text;
    [gHanLabel sizeToFit];
    const CGFloat w = NSWidth(gHanLabel.frame) + 20, h = NSHeight(gHanLabel.frame) + 10;
    gHanLabel.frame = NSMakeRect(10, 5, NSWidth(gHanLabel.frame), NSHeight(gHanLabel.frame));
    NSRect caret = NSZeroRect;
    @try { [sender attributesForCharacterIndex:0 lineHeightRectangle:&caret]; } @catch (NSException*) {}
    if (NSEqualRects(caret, NSZeroRect)) caret.origin = [NSEvent mouseLocation];
    NSScreen* screen = [NSScreen mainScreen];
    for (NSScreen* s in [NSScreen screens]) if (NSPointInRect(caret.origin, s.frame)) screen = s;
    const NSRect vf = screen.visibleFrame;
    CGFloat x = MAX(NSMinX(vf), MIN(NSMinX(caret), NSMaxX(vf) - w));
    CGFloat y = NSMinY(caret) - h - 4;
    if (y < NSMinY(vf)) y = NSMaxY(caret) + 4;   // sát đáy màn hình thì lên trên
    [gHanPanel setFrame:NSMakeRect(x, y, w, h) display:YES];
    [gHanPanel orderFrontRegardless];
}

- (void)hanSelect:(int)index client:(id)sender {
    dk_han_result r;
    if (!dk_han_select(gHan, index, &r) || !r.consumed) return;
    [self insert:[NSString stringWithUTF8String:r.commit] ?: @"" client:sender];
    [self hanRefresh:sender];
}

- (void)hanCommitRaw:(id)sender {
    dk_han_result r;
    if (gHan && dk_han_commit_raw(gHan, &r) && r.consumed) [self insert:[NSString stringWithUTF8String:r.commit] ?: @"" client:sender];
    HanHide();
}

// Phím khi đang ở kiểu Hán, theo đúng bản Windows và Linux
- (BOOL)handleHan:(NSEvent*)event client:(id)sender {
    const NSEventModifierFlags mf = event.modifierFlags;
    NSString* s = event.characters;
    const unichar c = s.length == 1 ? [s characterAtIndex:0] : 0;
    const BOOL option = (mf & NSEventModifierFlagOption) != 0;
    const BOOL printable = !option && c >= 0x20 && c < 0x7F;
    const BOOL letter = printable && c < 128 && isalpha((int)c);
    if (![self hanComposing]) {
        if (composing_ && !letter) [self commitComposing:sender];   // chữ Pāli đang soạn: chốt trước
        if (letter) {
            [self commitComposing:sender];
            dk_han_result r; dk_han_key(gHan, c, &r);
            [self hanRefresh:sender];
            return YES;
        }
        if (printable && dk_han_is_punct(gHan, c)) {        // dấu câu tiếng Hoa
            [self commitComposing:sender];
            [self insert:[NSString stringWithUTF8String:dk_han_punct(gHan, c)] ?: @"" client:sender];
            return YES;
        }
        dk_han_note(gHan, c);                               // phím đi thẳng (sau chữ số thì giữ . , :)
        return NO;
    }
    dk_han_result r;
    if (!option) {
        switch (event.keyCode) {
            case kVK_Escape: dk_han_reset(gHan); [self hanRefresh:sender]; return YES;
            case kVK_Return: case kVK_ANSI_KeypadEnter: [self hanCommitRaw:sender]; return YES;
            case kVK_Space:
                if (dk_han_candidate_count(gHan) > 0) { [self hanSelect:0 client:sender]; return YES; }
                [self hanCommitRaw:sender]; return NO;
            case kVK_PageUp: if (dk_han_flip(gHan, -1)) [self hanRefresh:sender]; return YES;
            case kVK_PageDown: if (dk_han_flip(gHan, +1)) [self hanRefresh:sender]; return YES;
            case kVK_Delete: dk_han_key(gHan, DK_KEY_BACKSPACE, &r); [self hanRefresh:sender]; return YES;
        }
        if (printable) {
            if (c == '-' || c == '=') { if (dk_han_flip(gHan, c == '-' ? -1 : +1)) [self hanRefresh:sender]; return YES; }
            if (c >= '1' && c <= '9') {
                if (c - '1' < dk_han_candidate_count(gHan)) [self hanSelect:c - '1' client:sender];
                return YES;                                 // số ngoài danh sách: bỏ qua
            }
            if (letter || c == '\'') { dk_han_key(gHan, c, &r); [self hanRefresh:sender]; return YES; }
            if (dk_han_is_punct(gHan, c)) {                 // chốt chữ đầu rồi chèn dấu
                dk_han_commit_first(gHan, &r);
                NSString* text = [NSString stringWithUTF8String:r.commit] ?: @"";
                NSString* mark = [NSString stringWithUTF8String:dk_han_punct(gHan, c)] ?: @"";
                [self insert:[text stringByAppendingString:mark] client:sender];
                HanHide();
                return YES;
            }
        }
    }
    [self hanCommitRaw:sender];                             // phím khác: chốt chữ la-tinh, phím đi tiếp
    return NO;
}

- (void)applyMethod:(int)m client:(id)sender {
    const int old = [self method];
    if (m == DK_METHOD_HAN_PINYIN && ![self hanAvailable]) return;   // chưa bật thử nghiệm, hoặc thiếu bảng
    [self commitComposing:sender];
    hanOn_ = m == DK_METHOD_HAN_PINYIN;
    hanAscii_ = NO;
    dk_set_option(eng_, DK_OPT_METHOD, hanOn_ ? lastMethod_ : m);
    if (dk_method_is_viet(m)) lastMethod_ = m;
    if (m == DK_METHOD_OFF && old != DK_METHOD_OFF) lastOn_ = old;
    NSUserDefaults* d = Defs();
    [d setInteger:m forKey:@"Method"];
    [d setInteger:lastMethod_ forKey:@"LastVietMethod"];
    [d setInteger:lastOn_ forKey:@"LastOnMethod"];
    [self syncModeWithClient:sender];
    if (m != old) DkHudShow(m, sender);
}

// Chọn chế độ (biểu tượng) khớp với kiểu gõ đang dùng
- (void)syncModeWithClient:(id)sender {
    NSString* want = ModeFor([self method]);
    TISInputSourceRef cur = TISCopyCurrentKeyboardInputSource();
    NSString* now = cur ? (__bridge NSString*)TISGetInputSourceProperty(cur, kTISPropertyInputSourceID) : nil;
    BOOL same = [now isEqualToString:want];
    if (cur) CFRelease(cur);
    BOOL resp = [sender respondsToSelector:@selector(selectInputMode:)];
    DkLog(@"sync: method=%d want=%@ now=%@ same=%d respondsSelectInputMode=%d", [self method], want, now, same, resp);
    if (same || !resp) return;
    syncing_ = YES;
    [sender selectInputMode:want];
    syncing_ = NO;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(0.4 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        TISInputSourceRef c = TISCopyCurrentKeyboardInputSource();
        NSString* after = c ? (__bridge NSString*)TISGetInputSourceProperty(c, kTISPropertyInputSourceID) : nil;
        NSURL* ic = c ? (__bridge NSURL*)TISGetInputSourceProperty(c, kTISPropertyIconImageURL) : nil;
        DkLog(@"sau 0.4s: nguon hien tai=%@ icon=%@", after, ic.path.lastPathComponent);
        if (c) CFRelease(c);
    });
}

// Người dùng chọn chế độ trong menu nguồn nhập (DhammaKey / DhammaKey Pāli / DhammaKey (tắt))
- (void)setValue:(id)value forTag:(long)tag client:(id)sender {
    DkLog(@"setValue tag=%ld value=%@ syncing=%d", tag, value, syncing_);
    if (tag != kTextServiceInputModePropertyTag || syncing_ || ![value isKindOfClass:[NSString class]]) {
        [super setValue:value forTag:tag client:sender];
        return;
    }
    int m = [value isEqualToString:kModeOff] ? DK_METHOD_OFF
          : [value isEqualToString:kModePali] ? DK_METHOD_PALI_VELTHUIS : lastMethod_;
    if ([value isEqualToString:kModeViet] && dk_method_is_viet([self method]))
        return;  // đã là tiếng Việt (Telex/VNI/VIQR), giữ kiểu đang dùng
    if ([value isEqualToString:kModeViet] && hanOn_) return;   // kiểu Hán dùng chung biểu tượng với tiếng Việt
    const BOOL changed = m != [self method];
    if (changed) {
        [self commitComposing:sender];
        hanOn_ = NO;
        dk_set_option(eng_, DK_OPT_METHOD, m);
        NSUserDefaults* d = Defs();
        [d setInteger:m forKey:@"Method"];
    }
    // Biểu tượng trên thanh menu lấy theo CHẾ ĐỘ NGUỒN NHẬP đang chọn trong macOS, không theo engine.
    // Trước đây nhánh này chỉ đổi engine, nên chọn "Tắt – gõ tiếng Anh" vẫn hiện chữ V. Nay đồng bộ lại
    // chế độ nguồn nhập (cờ syncing_ chặn vòng lặp khi selectInputMode gọi lại setValue).
    [self syncModeWithClient:sender];
    if (changed) DkHudShow(m, sender);
}

- (void)toggleVietnamese {
    int back = lastOn_ == DK_METHOD_OFF || (lastOn_ == DK_METHOD_HAN_PINYIN && ![self hanAvailable]) ? lastMethod_ : lastOn_;
    [self applyMethod:([self method] == DK_METHOD_OFF ? back : DK_METHOD_OFF) client:[self client]];
}

// ---- chữ đang soạn / chốt ----
- (void)showPreedit:(const char*)utf8 client:(id)sender {
    NSString* s = utf8 ? [NSString stringWithUTF8String:utf8] : @"";
    if (!s) s = @"";
    if (s.length == 0) {
        if (composing_) [sender setMarkedText:@"" selectionRange:NSMakeRange(0, 0)
                             replacementRange:NSMakeRange(NSNotFound, NSNotFound)];
        composing_ = NO;
        return;
    }
    NSDictionary* attrs = @{NSUnderlineStyleAttributeName: @(NSUnderlineStyleSingle)};
    NSAttributedString* a = [[NSAttributedString alloc] initWithString:s attributes:attrs];
    [sender setMarkedText:a selectionRange:NSMakeRange(s.length, 0)
         replacementRange:NSMakeRange(NSNotFound, NSNotFound)];
    composing_ = YES;
}

- (void)insert:(NSString*)s client:(id)sender {
    [sender insertText:s replacementRange:NSMakeRange(NSNotFound, NSNotFound)];
    composing_ = NO;
}

- (void)commitComposing:(id)sender {
    if ([self hanComposing]) { [self hanCommitRaw:sender]; return; }
    if (!composing_) { dk_reset(eng_); return; }
    dk_result c; dk_commit(eng_, &c);
    NSString* s = c.preedit ? [NSString stringWithUTF8String:c.preedit] : @"";
    [self insert:(s ? s : @"") client:sender];
}

- (void)commitComposition:(id)sender { [self commitComposing:sender]; }
// Cửa sổ dòng lệnh: Terminal, iTerm, Warp, Alacritty, kitty, WezTerm, Ghostty
static BOOL IsConsoleApp(NSString* bid) {
    static NSSet* s = [NSSet setWithArray:@[@"com.apple.Terminal", @"com.googlecode.iterm2", @"dev.warp.Warp-Stable",
                                            @"io.alacritty", @"net.kovidgoyal.kitty", @"com.github.wez.wezterm",
                                            @"com.mitchellh.ghostty"]];
    return bid && [s containsObject:bid];
}

// Tự tắt Telex/Simple Telex… có sẵn của Apple MỘT LẦN DUY NHẤT, lần đầu DhammaKey được kích hoạt.
// Không cần mở "DhammaKey Settings.app" (Bảng điều khiển là app riêng, bị Gatekeeper chặn khi
// chưa ký; bộ gõ này chạy qua InputMethodKit, macOS không chặn kiểu đó). Chỉ đụng nguồn nhập của
// Apple — chương trình gõ của hãng khác (OpenKey, EVKey…) vẫn để Bảng điều khiển hỏi trước khi tắt.
- (void)autoResolveAppleConflictOnce {
    NSUserDefaults* d = Defs();
    if ([d boolForKey:@"AutoConflictDone"]) return;
    // Trước đây cờ được đặt TRƯỚC khi thử: nếu lần đó thất bại thì không bao giờ thử lại. Nay chỉ đánh dấu
    // xong khi không còn nguồn nhập Apple nào; chưa xong thì thử lại ở lần kích hoạt sau (tối đa 20 lần).
    NSInteger tries = [d integerForKey:@"AutoConflictTries"] + 1;
    [d setInteger:tries forKey:@"AutoConflictTries"];
    macconflict::Result r = macconflict::DisableAppleBuiltIn();
    DkLog(@"autoResolveAppleConflictOnce lan %ld: con lai %lu nguon Apple", (long)tries, (unsigned long)r.failed.size());
    if (r.failed.empty() || tries >= 20) [d setBool:YES forKey:@"AutoConflictDone"];
    [d synchronize];
}

- (void)activateServer:(id)sender {
    dk_reset(eng_); composing_ = NO; if (gHan) dk_han_reset(gHan); HanHide(); [self loadSettings];
    NSString* bid = [sender respondsToSelector:@selector(bundleIdentifier)] ? [sender bundleIdentifier] : nil;
    console_ = IsConsoleApp(bid) && DefInt(Defs(), @"ConsoleGuard", 1) != 0;
    DkLog(@"activateServer bid=%@ method=%d", bid, [self method]);
    DkLogSources();
    [self autoResolveAppleConflictOnce];
    [self syncModeWithClient:sender];   // Bảng điều khiển có thể vừa đổi kiểu gõ
    [self maybePatchUpdate];
    [self maybeUpdateCheck];
}
// Kiểm bản mới 7 ngày một lần, như bộ gõ Windows (TextService::MaybeCheckUpdate), theo công tắc
// "Tự kiểm tra cập nhật mỗi tuần" (AutoUpdateCheck). Bảng điều khiển chỉ hiện cửa sổ khi có bản mới.
// Lượt kiểm này gửi kèm loại máy để đếm số máy (settings/net.h; Chính sách bảo mật mục 3).
- (void)maybeUpdateCheck {
    static BOOL asked = NO;
    if (asked) return;
    asked = YES;
    NSUserDefaults* d = Defs();
    if (DefInt(d, @"AutoUpdateCheck", 1) == 0) return;
    NSInteger today = (NSInteger)([[NSDate date] timeIntervalSince1970] / 86400.0);
    if (today - [d integerForKey:@"LastUpdateCheck"] < 7) return;
    [d setInteger:today forKey:@"LastUpdateCheck"];
    [d synchronize];
    [self runSettingsWithArgs:@[@"--check-update"]];
}
// Cập nhật vá: tối đa một lần mỗi ngày, lặng lẽ (Bảng điều khiển tự bỏ qua nếu công tắc "Tự cập nhật" tắt hoặc bản này chưa bật).
- (void)maybePatchUpdate {
    static BOOL asked = NO;   // mỗi lần bộ gõ chạy chỉ hỏi một lần
    if (asked) return;
    asked = YES;
    NSUserDefaults* d = Defs();
    if (DefInt(d, @"AutoPatchUpdate", 1) == 0) return;
    NSInteger today = (NSInteger)([[NSDate date] timeIntervalSince1970] / 86400.0);
    if (today - [d integerForKey:@"LastPatchCheck"] < 1) return;
    [d setInteger:today forKey:@"LastPatchCheck"];
    [d synchronize];
    [self runSettingsWithArgs:@[@"--patch-update"]];
}
- (void)deactivateServer:(id)sender { [self commitComposing:sender]; HanHide(); }

// ---- phím ----
static BOOL IsAltKeyLetter(unichar c) {
    unichar lo = (c >= 'A' && c <= 'Z') ? c + 32 : c;
    for (int i = 0; i < DK_PALI_ALT_COUNT; ++i) if (kDkPaliAltKeys[i].key == (char)lo && lo < 128) return YES;
    return NO;
}

// Option + n/i/u/e/` là phím chết của macOS: charactersIgnoringModifiers không trả đúng chữ.
// Dò chữ theo vị trí phím (bàn phím ANSI/JIS cùng vị trí chữ cái).
static unichar LetterFromKeyCode(unsigned short kc) {
    switch (kc) {
        case kVK_ANSI_A: return 'a'; case kVK_ANSI_B: return 'b'; case kVK_ANSI_C: return 'c';
        case kVK_ANSI_D: return 'd'; case kVK_ANSI_E: return 'e'; case kVK_ANSI_F: return 'f';
        case kVK_ANSI_G: return 'g'; case kVK_ANSI_H: return 'h'; case kVK_ANSI_I: return 'i';
        case kVK_ANSI_J: return 'j'; case kVK_ANSI_K: return 'k'; case kVK_ANSI_L: return 'l';
        case kVK_ANSI_M: return 'm'; case kVK_ANSI_N: return 'n'; case kVK_ANSI_O: return 'o';
        case kVK_ANSI_P: return 'p'; case kVK_ANSI_Q: return 'q'; case kVK_ANSI_R: return 'r';
        case kVK_ANSI_S: return 's'; case kVK_ANSI_T: return 't'; case kVK_ANSI_U: return 'u';
        case kVK_ANSI_V: return 'v'; case kVK_ANSI_W: return 'w'; case kVK_ANSI_X: return 'x';
        case kVK_ANSI_Y: return 'y'; case kVK_ANSI_Z: return 'z';
        default: return 0;
    }
}

// Cần thêm sự kiện phím bổ trợ để nhận nhấn nhả Shift
- (NSUInteger)recognizedEvents:(id)sender { (void)sender; return NSEventMaskKeyDown | NSEventMaskFlagsChanged; }

// Kiểu Hán: nhấn rồi nhả riêng Shift (dưới nửa giây) để đổi Trung / Anh
- (void)handleFlags:(NSEvent*)event client:(id)sender {
    const BOOL shiftKey = event.keyCode == kVK_Shift || event.keyCode == kVK_RightShift;
    const NSEventModifierFlags others = NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagCommand;
    if (!hanOn_ || !shiftKey || (event.modifierFlags & others)) { shiftAt_ = 0; return; }
    if (event.modifierFlags & NSEventModifierFlagShift) { shiftAt_ = event.timestamp; return; }
    const BOOL tap = shiftAt_ > 0 && event.timestamp - shiftAt_ < 0.5;
    shiftAt_ = 0;
    if (!tap) return;
    if ([self hanComposing]) [self hanCommitRaw:sender];
    hanAscii_ = !hanAscii_;
    DkHudShow(hanAscii_ ? DK_METHOD_OFF : DK_METHOD_HAN_PINYIN, sender);
}

- (BOOL)handleEvent:(NSEvent*)event client:(id)sender {
    if (event && event.type == NSEventTypeFlagsChanged) { [self handleFlags:event client:sender]; return NO; }
    if (!event || event.type != NSEventTypeKeyDown) return NO;
    shiftAt_ = 0;
    NSEventModifierFlags mf = event.modifierFlags;
    NSString* base = event.charactersIgnoringModifiers;
    unichar b = base.length ? [base characterAtIndex:0] : 0;

    // Xoay vòng: Control + Shift + Cách; bật/tắt: Control + ` ; Pāli: Control + Shift + P
    if ((mf & NSEventModifierFlagControl) && !(mf & (NSEventModifierFlagCommand | NSEventModifierFlagOption))) {
        // Control + ` (bàn phím Mỹ) hoặc Control + Shift + Cách (mọi bàn phím, kể cả JIS không có phím `)
        if ((mf & NSEventModifierFlagShift) && event.keyCode == kVK_Space) {   // xoay vòng Việt → Pāli → Anh
            [self applyMethod:dk_method_next_enabled([self method], lastMethod_, [self hanAvailable] ? 1 : 0, DefInt(Defs(), @"VietOff", 0) == 0, DefInt(Defs(), @"PaliOff", 0) == 0) client:sender];
            NSBeep(); return YES;
        }
        if (b == '`' || event.keyCode == kVK_ANSI_Grave) {                      // kiểu đang gõ ↔ Anh
            int back = lastOn_ == DK_METHOD_OFF || (lastOn_ == DK_METHOD_HAN_PINYIN && ![self hanAvailable]) ? lastMethod_ : lastOn_;
            [self applyMethod:([self method] == DK_METHOD_OFF ? back : DK_METHOD_OFF) client:sender];
            NSBeep(); return YES;
        }
        if ((b == 'p' || b == 'P' || event.keyCode == kVK_ANSI_P) && (mf & NSEventModifierFlagShift)) {
            [self applyMethod:([self method] == DK_METHOD_PALI_VELTHUIS ? lastMethod_ : DK_METHOD_PALI_VELTHUIS) client:sender];
            NSBeep(); return YES;
        }
    }
    if ([self method] == DK_METHOD_OFF) return NO;

    // Ô mật khẩu (nếu bật PasswordGuard) và cửa sổ dòng lệnh (ConsoleGuard): để phím đi thẳng
    if ((passwordGuard_ && IsSecureEventInputEnabled()) || console_) { [self commitComposing:sender]; return NO; }

    // Phím tắt hệ thống (Command, Control): chốt từ, trả phím cho ứng dụng
    if (mf & (NSEventModifierFlagCommand | NSEventModifierFlagControl)) {
        [self commitComposing:sender]; return NO;
    }
    if (hanOn_) {
        // Option + chữ Pāli vẫn dùng được trong kiểu Hán: chốt pinyin rồi đi tiếp xuống nhánh Pāli
        const unichar lo = LetterFromKeyCode(event.keyCode);
        if (!((mf & NSEventModifierFlagOption) && lo && IsAltKeyLetter(lo)))
            return hanAscii_ && !composing_ ? NO : [self handleHan:event client:sender];
        if ([self hanComposing]) [self hanCommitRaw:sender];
    }

    uint32_t ch = 0, fl = 0;
    // Bàn phím JIS (Nhật) không có Option phải, nên nhận cả hai phím Option
    BOOL rightOption = (mf & NSEventModifierFlagOption) != 0;
    if (rightOption) {
        // Option phải + chữ = AltGr → Pāli
        unichar kc = LetterFromKeyCode(event.keyCode);
        if (kc) b = kc;   // luôn dựa vào vị trí phím khi giữ Option
        if (!IsAltKeyLetter(b)) { [self commitComposing:sender]; return NO; }
        BOOL upper = ((mf & NSEventModifierFlagShift) != 0) != ((mf & NSEventModifierFlagCapsLock) != 0);
        unichar lo = (b >= 'A' && b <= 'Z') ? b + 32 : b;
        ch = upper ? (uint32_t)(lo - 32) : (uint32_t)lo;
        fl = DK_FLAG_ALTGR;
    } else if (mf & NSEventModifierFlagOption) {
        // Option trái: để hệ thống tự xử lý
        [self commitComposing:sender]; return NO;
    } else if (event.keyCode == kVK_Delete) {
        ch = DK_KEY_BACKSPACE;
    } else {
        NSString* s = event.characters;
        if (s.length != 1) { [self commitComposing:sender]; return NO; }
        unichar c = [s characterAtIndex:0];
        if (c < 0x20 || c == 0x7F || (c >= 0xF700 && c <= 0xF8FF)) {   // Enter, Tab, Esc, mũi tên…
            [self commitComposing:sender];
            return NO;   // phím điều khiển: chốt từ rồi trả lại phím cho ứng dụng
        }
        ch = c;
    }

    // Khi chưa soạn dở, chỉ nhận chữ cái, dấu Velthuis và AltGr — các phím khác (số, dấu câu) đi thẳng
    BOOL letter = (ch < 128) && isalpha((int)ch);
    BOOL paliMark = [self method] == DK_METHOD_PALI_VELTHUIS && (ch == '"' || ch == '~' || ch == '.');
    if (!composing_ && ch != DK_KEY_BACKSPACE && !letter && !paliMark && !(fl & DK_FLAG_ALTGR)) {
        // VNI/VIQR dùng số và dấu câu làm phím dấu: để lõi quyết định
        dk_result probe; dk_process_key(eng_, ch, fl, &probe);
        if (probe.consumed) { [self showPreedit:probe.preedit client:sender]; return YES; }
        dk_reset(eng_); return NO;
    }
    if (!composing_ && ch == DK_KEY_BACKSPACE) return NO;

    dk_result r; dk_process_key(eng_, ch, fl, &r);
    if (r.consumed) { [self showPreedit:r.preedit client:sender]; return YES; }

    // Phím không thuộc bộ gõ: chốt từ đang soạn
    NSString* word = @"";
    if (r.commit && r.preedit) word = [NSString stringWithUTF8String:r.preedit] ?: @"";
    else if (composing_) { dk_result c; dk_commit(eng_, &c); word = c.preedit ? ([NSString stringWithUTF8String:c.preedit] ?: @"") : @""; }

    if (ch != DK_KEY_BACKSPACE && ch >= 0x20 && ch != 0x7F) {
        [self insert:[word stringByAppendingString:[NSString stringWithFormat:@"%C", (unichar)ch]] client:sender];
        dk_reset(eng_);
        return YES;
    }
    BOOL was = composing_;
    if (was) [self insert:word client:sender];
    dk_reset(eng_);
    return NO;   // Backspace… đã chốt từ xong, trả lại phím cho ứng dụng
}

// ---- Menu trên thanh menu ----
// Biểu tượng nét mảnh (SF Symbols, macOS 11 trở lên); máy cũ hơn không có thì menu chỉ có chữ.
static NSImage* Sym(NSString* name) {
    if (@available(macOS 11.0, *)) {
        NSImage* i = [NSImage imageWithSystemSymbolName:name accessibilityDescription:nil];
        return i;
    }
    return nil;
}

- (NSMenuItem*)item:(NSString*)title symbol:(NSString*)sym action:(SEL)act tag:(int)tag {
    NSMenuItem* mi = [[NSMenuItem alloc] initWithTitle:title action:act keyEquivalent:@""];
    mi.target = self; mi.tag = tag;
    NSImage* img = Sym(sym);
    if (img) mi.image = img;
    return mi;
}

- (NSMenu*)menu {
    // Ngôn ngữ menu theo trang Giao diện của Bảng điều khiển (UiLang: 0 Việt, 1 Anh, 2 Hoa); chữ giống menu khay Windows
    const int ui = UiLangNow(Defs());
    auto tr = [ui](NSString* vi, NSString* en, NSString* zh) { return PickText(ui, vi, en, zh); };
    NSMenu* m = [[NSMenu alloc] initWithTitle:@"DhammaKey"];
    const int cur = [self method];
    const BOOL pali = cur == DK_METHOD_PALI_VELTHUIS;
    const int viet = dk_method_is_viet(cur) ? cur : lastMethod_;
    // Mỗi ngôn ngữ một dòng thường, bấm là chọn (mẫu duyệt 29/12/2026); bỏ mục "Tắt": Control+` chuyển sang tiếng Anh
    NSMenuItem* vi = [self item:tr(DK_TXT_VIETNAMESE) symbol:@"keyboard" action:@selector(pickMethod:) tag:viet];
    vi.state = dk_method_is_viet(cur) ? NSControlStateValueOn : NSControlStateValueOff;
    if (DefInt(Defs(), @"VietOff", 0) == 0 || dk_method_is_viet(cur)) [m addItem:vi];
    NSMenuItem* pi = [self item:tr(DK_TXT_MENU_PALI) symbol:@"book.closed" action:@selector(pickMethod:)
                            tag:DK_METHOD_PALI_VELTHUIS];
    pi.state = pali ? NSControlStateValueOn : NSControlStateValueOff;
    if (DefInt(Defs(), @"PaliOff", 0) == 0 || pali) [m addItem:pi];
    const BOOL han = cur == DK_METHOD_HAN_PINYIN;
    if ([self hanAvailable]) {
        NSMenuItem* zi = [self item:tr(DK_TXT_MENU_CHINESE) symbol:@"character" action:@selector(pickMethod:) tag:DK_METHOD_HAN_PINYIN];
        zi.state = han ? NSControlStateValueOn : NSControlStateValueOff;
        [m addItem:zi];
    }
    [m addItem:[NSMenuItem separatorItem]];
    if (han) {   // Giản thể / Phồn thể
        const BOOL trad = DefInt(Defs(), @"HanTraditional", 0) != 0;
        NSMenuItem* sc = [self item:tr(DK_TXT_SIMPLIFIED) symbol:@"character" action:@selector(pickScript:) tag:0];
        NSMenuItem* tc = [self item:tr(DK_TXT_TRADITIONAL) symbol:@"character" action:@selector(pickScript:) tag:1];
        (trad ? tc : sc).state = NSControlStateValueOn;
        [m addItem:sc]; [m addItem:tc];
        [m addItem:[NSMenuItem separatorItem]];
    }
    // Kiểu gõ phụ chỉ có nghĩa với tiếng Việt
    if (dk_method_is_viet(cur)) {
        struct Style { const char* t; int v; };
        const Style styles[] = {{"Telex", DK_METHOD_TELEX}, {"VNI", DK_METHOD_VNI}, {"VIQR", DK_METHOD_VIQR}};
        NSMenu* sub = [[NSMenu alloc] initWithTitle:@""];
        NSString* current = @"";
        for (int i = 0; i < 3; ++i) {
            NSString* name = [NSString stringWithUTF8String:styles[i].t];
            NSMenuItem* mi = [self item:name symbol:@"keyboard" action:@selector(pickMethod:) tag:styles[i].v];
            if (styles[i].v == viet) { mi.state = NSControlStateValueOn; current = name; }
            [sub addItem:mi];
        }
        NSMenuItem* style = [[NSMenuItem alloc] initWithTitle:[tr(DK_TXT_INPUT_STYLE) stringByAppendingString:current]
                                                      action:nil keyEquivalent:@""];
        style.submenu = sub;
        [m addItem:style];
        [m addItem:[NSMenuItem separatorItem]];
    }
    [m addItem:[self item:tr(DK_TXT_CONVERT_TEXT)
                   symbol:@"arrow.left.arrow.right" action:@selector(openConvert:) tag:0]];
    [m addItem:[self item:tr(DK_TXT_DHAMMAKEY_CONTROL_PANEL)
                   symbol:@"gearshape" action:@selector(openSettings:) tag:0]];
    return m;
}

// Bảng điều khiển (DhammaKey Settings.app): ưu tiên ~/Applications, rồi /Applications
static NSString* SettingsAppPath(void) {
    NSArray* dirs = @[[NSHomeDirectory() stringByAppendingPathComponent:@"Applications"], @"/Applications"];
    for (NSString* d in dirs) {
        NSString* p = [d stringByAppendingPathComponent:@"DhammaKey Settings.app"];
        if ([[NSFileManager defaultManager] fileExistsAtPath:p]) return p;
    }
    return nil;
}

// Chạy Bảng điều khiển kèm tham số (--update, --about); không tham số thì mở/đưa lên trước
- (void)runSettingsWithArgs:(NSArray*)args {
    NSString* app = SettingsAppPath();
    if (!app) { NSBeep(); return; }
    NSString* exe = [app stringByAppendingPathComponent:@"Contents/MacOS/DhammaKey Settings"];
    // Bản vá của Bảng điều khiển (đã kiểm chữ ký) nếu có; không thì bản trong ~/Applications
    const char* pe = dkx_patched_settings_exe();
    if (pe && *pe && [[NSFileManager defaultManager] isExecutableFileAtPath:[NSString stringWithUTF8String:pe]])
        exe = [NSString stringWithUTF8String:pe];
    NSTask* t = [[NSTask alloc] init];
    t.launchPath = exe;
    t.arguments = args;
    @try { [t launch]; } @catch (NSException* e) { NSBeep(); }
}
// Bảng điều khiển (bản 26): trước gọi NSWorkspace openURL, nhưng khi ứng dụng đã chạy ngầm hoặc LaunchServices chặn
// thì không mở cửa sổ.
// Bản 32: luôn chạy thẳng tệp;
// Bảng điều khiển tự giữ một bản duy nhất, bản chạy sau nhắn bản cũ hiện cửa sổ lên rồi thoát (QLocalServer trong settings/main.cpp).
- (void)openSettings:(id)sender { [self runSettingsWithArgs:@[@"--show"]]; }
- (void)openConvert:(id)sender { [self runSettingsWithArgs:@[@"--convert"]]; }

- (void)pickScript:(id)sender {
    NSMenuItem* mi = [sender isKindOfClass:[NSDictionary class]] ? sender[kIMKCommandMenuItemName] : sender;
    if (![mi isKindOfClass:[NSMenuItem class]]) return;
    [Defs() setInteger:mi.tag forKey:@"HanTraditional"];
    if (gHan) dk_han_set_option(gHan, DK_HAN_OPT_TRADITIONAL, (int)mi.tag);
}

- (void)pickMethod:(id)sender {
    NSMenuItem* mi = [sender isKindOfClass:[NSDictionary class]] ? sender[kIMKCommandMenuItemName] : sender;
    if ([mi isKindOfClass:[NSMenuItem class]]) [self applyMethod:(int)mi.tag client:[self client]];
}

@end

// ---- Popup báo đổi kiểu gõ ----
// Biểu tượng nguồn nhập trên thanh menu nay luôn là phím ṃ (icon.icns, 02/12/2026; bánh xe Pháp để dành cho Hub); macOS không đổi biểu tượng
// theo chế độ ẩn (bản 21–23 đã thử), nên mỗi lần người dùng đổi E/V/P thì hiện một popup 5 giây rồi mờ dần 3 giây.
// Không lấy tiêu điểm bàn phím (NSPanel nonactivating, bấm xuyên qua).
// Vị trí theo cài đặt HudPos: 0 = ngay dưới bánh xe trên thanh menu (mặc định), 1 = gần chỗ đang gõ.

// Bánh xe Pháp tám nan, vẽ vector (cùng hình với wheelPixmap() của Bảng điều khiển, khung 100)
@interface DkWheelView : NSView
@end
@implementation DkWheelView
- (void)drawRect:(NSRect)dirty {
    NSRect b = self.bounds;
    CGFloat k = MIN(b.size.width, b.size.height) / 100.0;
    NSPoint c = NSMakePoint(NSMidX(b), NSMidY(b));
    [[NSColor colorWithSRGBRed:0xD9/255.0 green:0x77/255.0 blue:0x57/255.0 alpha:1] set];
    NSBezierPath* rim = [NSBezierPath bezierPathWithOvalInRect:NSMakeRect(c.x - 38*k, c.y - 38*k, 76*k, 76*k)];
    rim.lineWidth = 9*k; [rim stroke];
    NSBezierPath* sp = [NSBezierPath bezierPath];
    sp.lineWidth = 6.5*k; sp.lineCapStyle = NSLineCapStyleRound;
    for (int i = 0; i < 8; ++i) {   // tám nan
        CGFloat a = (22.5 + i * 45) * M_PI / 180;
        [sp moveToPoint:NSMakePoint(c.x + cos(a)*9*k, c.y + sin(a)*9*k)];
        [sp lineToPoint:NSMakePoint(c.x + cos(a)*36*k, c.y + sin(a)*36*k)];
    }
    [sp stroke];
    [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(c.x - 8*k, c.y - 8*k, 16*k, 16*k)] fill];   // trục
}
@end

static NSPanel* gHud = nil;
static DkWheelView* gHudWheel = nil;
static NSTextField* gHudLetter = nil;
static NSTextField* gHudName = nil;
static NSUInteger gHudGen = 0;
static const CGFloat kHudW = 176, kHudH = 104;

static NSTextField* HudLabel(CGFloat size, NSFontWeight w, NSColor* col) {
    NSTextField* t = [NSTextField labelWithString:@""];
    t.font = [NSFont systemFontOfSize:size weight:w];
    t.textColor = col;
    t.alignment = NSTextAlignmentCenter;
    return t;
}

static void HudBuild(void) {
    if (gHud) return;
    gHud = [[NSPanel alloc] initWithContentRect:NSMakeRect(0, 0, kHudW, kHudH)
                                      styleMask:(NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel)
                                        backing:NSBackingStoreBuffered defer:NO];
    gHud.level = NSStatusWindowLevel;
    gHud.opaque = NO;
    gHud.backgroundColor = [NSColor clearColor];
    gHud.hasShadow = YES;
    gHud.ignoresMouseEvents = YES;
    gHud.releasedWhenClosed = NO;
    gHud.hidesOnDeactivate = NO;
    gHud.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces | NSWindowCollectionBehaviorFullScreenAuxiliary
                            | NSWindowCollectionBehaviorTransient | NSWindowCollectionBehaviorIgnoresCycle;
    NSVisualEffectView* fx = [[NSVisualEffectView alloc] initWithFrame:NSMakeRect(0, 0, kHudW, kHudH)];
    if (@available(macOS 10.14, *)) fx.material = NSVisualEffectMaterialHUDWindow;
    else fx.material = NSVisualEffectMaterialPopover;
    fx.state = NSVisualEffectStateActive;
    fx.blendingMode = NSVisualEffectBlendingModeBehindWindow;
    fx.wantsLayer = YES;
    fx.layer.cornerRadius = 12;            // bo 4 góc, cùng kiểu thông báo "Kiểm tra cập nhật" (28/11/2026)
    fx.layer.masksToBounds = YES;
    fx.layer.borderWidth = 1.2;
    fx.layer.borderColor = [NSColor colorWithSRGBRed:0x8C/255.0 green:0x5A/255.0 blue:0x7C/255.0 alpha:0.6].CGColor;
    NSView* tint = [[NSView alloc] initWithFrame:fx.bounds];   // lớp tím Vỏ sẫm trong suốt một phần trên kính mờ
    tint.wantsLayer = YES;
    tint.layer.backgroundColor = [NSColor colorWithSRGBRed:0x2A/255.0 green:0x0F/255.0 blue:0x24/255.0 alpha:0.62].CGColor;
    tint.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    [fx addSubview:tint];
    gHudWheel = [[DkWheelView alloc] initWithFrame:NSMakeRect(0, 0, 30, 30)];
    gHudLetter = HudLabel(36, NSFontWeightBold, [NSColor colorWithSRGBRed:0xF8/255.0 green:0xF4/255.0 blue:0xEE/255.0 alpha:1]);
    gHudName = HudLabel(13, NSFontWeightMedium, [NSColor colorWithSRGBRed:0xD9/255.0 green:0xC3/255.0 blue:0xD2/255.0 alpha:1]);
    [fx addSubview:gHudWheel]; [fx addSubview:gHudLetter]; [fx addSubview:gHudName];
    gHud.contentView = fx;
}

// Vị trí bánh xe (menu nguồn nhập) trên thanh menu, toạ độ Cocoa. Cửa sổ đó thuộc tiến trình
// TextInputMenuAgent; đọc vị trí và tên tiến trình không cần quyền ghi màn hình. Không thấy thì trả NSZeroRect.
static NSRect InputMenuRect(void) {
    NSRect found = NSZeroRect;
    CFArrayRef list = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly, kCGNullWindowID);
    if (!list) return found;
    NSScreen* primary = [NSScreen screens].firstObject;
    CGFloat primaryH = primary ? NSMaxY(primary.frame) : 0;
    NSScreen* want = [NSScreen mainScreen];
    for (NSDictionary* w in (__bridge NSArray*)list) {
        if (![w[(__bridge NSString*)kCGWindowOwnerName] isEqualToString:@"TextInputMenuAgent"]) continue;
        CGRect cg;
        if (!CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)w[(__bridge NSString*)kCGWindowBounds], &cg)) continue;
        if (cg.size.width < 8 || cg.size.width > 120 || cg.size.height > 40) continue;   // chỉ ô biểu tượng, không phải menu đang mở
        NSRect r = NSMakeRect(cg.origin.x, primaryH - cg.origin.y - cg.size.height, cg.size.width, cg.size.height);
        if (NSIsEmptyRect(found)) found = r;
        if (want && NSIntersectsRect(r, want.frame)) { found = r; break; }
    }
    CFRelease(list);
    return found;
}

static NSScreen* ScreenFor(NSPoint p) {
    for (NSScreen* s in [NSScreen screens]) if (NSPointInRect(p, s.frame)) return s;
    return [NSScreen mainScreen];
}

static NSPoint HudOrigin(id client) {
    if (DefInt(Defs(), @"HudPos", 0) == 1 && [client respondsToSelector:@selector(attributesForCharacterIndex:lineHeightRectangle:)]) {
        NSRect caret = NSZeroRect;
        @try { [client attributesForCharacterIndex:0 lineHeightRectangle:&caret]; } @catch (NSException*) {}
        if (!NSEqualRects(caret, NSZeroRect)) {
            NSRect vf = ScreenFor(caret.origin).visibleFrame;
            CGFloat x = NSMidX(caret) - kHudW / 2;
            CGFloat y = NSMinY(caret) - kHudH - 10;                    // dưới dòng đang gõ
            if (y < NSMinY(vf)) y = NSMaxY(caret) + 10;                // sát đáy màn hình thì lên trên
            x = MAX(NSMinX(vf) + 8, MIN(x, NSMaxX(vf) - kHudW - 8));
            y = MAX(NSMinY(vf) + 8, MIN(y, NSMaxY(vf) - kHudH - 8));
            return NSMakePoint(x, y);
        }
    }
    NSRect icon = InputMenuRect();
    NSScreen* scr = NSIsEmptyRect(icon) ? [NSScreen mainScreen] : ScreenFor(NSMakePoint(NSMidX(icon), NSMidY(icon)));
    NSRect vf = scr.visibleFrame;
    (void)icon;   // cùng chỗ với thông báo cập nhật của Bảng điều khiển: góc phải, ngay dưới thanh menu, cách mép 14
    return NSMakePoint(NSMaxX(vf) - kHudW - 14, NSMaxY(vf) - kHudH - 14);
}

static void DkHudShow(int m, id client) {
    if (!DefInt(Defs(), @"HudShow", 1)) return;   // macOS bật sẵn: biểu tượng thanh menu không đổi theo kiểu gõ
    dispatch_async(dispatch_get_main_queue(), ^{
        HudBuild();
        const int ui = UiLangNow(Defs());
        auto tr = [ui](NSString* vi, NSString* en, NSString* zh) { return PickText(ui, vi, en, zh); };
        NSString* letter = m == DK_METHOD_OFF ? @"E" : m == DK_METHOD_HAN_PINYIN ? @"中" : (m == DK_METHOD_PALI_VELTHUIS ? @"P" : @"V");
        NSString* name = m == DK_METHOD_OFF ? tr(DK_TXT_OFF_TYPE_ENGLISH)
                       : m == DK_METHOD_HAN_PINYIN ? tr(DK_TXT_MENU_CHINESE)
                       : m == DK_METHOD_PALI_VELTHUIS ? @"Pāli (Velthuis)"
                       : m == DK_METHOD_VNI ? @"VNI" : m == DK_METHOD_VIQR ? @"VIQR" : @"Telex";
        gHudLetter.stringValue = letter; [gHudLetter sizeToFit];
        gHudName.stringValue = name;
        gHudWheel.alphaValue = m == DK_METHOD_OFF ? 0.45 : 1.0;           // E: bánh xe mờ = đang tắt
        // Hàng trên: [bánh xe] [chữ], căn giữa; dưới là tên kiểu gõ
        CGFloat lw = NSWidth(gHudLetter.frame), lh = NSHeight(gHudLetter.frame);
        CGFloat rowW = 30 + 10 + lw, rx = (kHudW - rowW) / 2, rowY = 38;
        gHudWheel.frame = NSMakeRect(rx, rowY + (lh - 30) / 2, 30, 30);
        gHudLetter.frame = NSMakeRect(rx + 40, rowY, lw, lh);
        gHudName.frame = NSMakeRect(8, 12, kHudW - 16, 20);
        [gHudWheel setNeedsDisplay:YES];
        [gHud setFrameOrigin:HudOrigin(client)];
        [NSAnimationContext runAnimationGroup:^(NSAnimationContext* ctx) {   // cắt ngang lượt mờ đang chạy
            ctx.duration = 0;
            gHud.animator.alphaValue = 1.0;
        } completionHandler:nil];
        gHud.alphaValue = 1.0;
        [gHud orderFrontRegardless];
        const NSUInteger gen = ++gHudGen;                                // đổi liên tục: chỉ lần cuối mới đếm giờ tắt
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(5.0 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
            if (gen != gHudGen) return;
            [NSAnimationContext runAnimationGroup:^(NSAnimationContext* ctx) {
                ctx.duration = 3.0;                                      // hiện 5 giây, mờ dần 3 giây
                gHud.animator.alphaValue = 0.0;
            } completionHandler:^{
                if (gen == gHudGen) [gHud orderOut:nil];
            }];
        });
    });
}
