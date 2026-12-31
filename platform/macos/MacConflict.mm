/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
#import <AppKit/AppKit.h>
#import <Carbon/Carbon.h>
#include "MacConflict.h"

namespace macconflict {

static NSString* const kOwnPrefix = @"org.dhammaware.";

// Tên chương trình gõ tiếng Việt chạy nền (so không phân biệt hoa thường, bỏ khoảng trắng)
static NSArray<NSString*>* KnownApps(void) {
    return @[@"openkey", @"evkey", @"gotiengviet", @"gõtiếngviệt", @"nakl", @"unikey", @"vietkey", @"xkey"];
}
static NSString* Norm(NSString* s) {
    return [[s lowercaseString] stringByReplacingOccurrencesOfString:@" " withString:@""];
}

static NSArray* ViSources(BOOL withParents) {
    NSMutableArray* out = [NSMutableArray array];
    NSDictionary* filter = @{(__bridge NSString*)kTISPropertyInputSourceIsEnabled: @YES};
    CFArrayRef list = TISCreateInputSourceList((__bridge CFDictionaryRef)filter, false);
    if (!list) return out;
    for (CFIndex i = 0; i < CFArrayGetCount(list); ++i) {
        TISInputSourceRef s = (TISInputSourceRef)CFArrayGetValueAtIndex(list, i);
        NSString* type = (__bridge NSString*)TISGetInputSourceProperty(s, kTISPropertyInputSourceType);
        // Chỉ lấy chế độ của bộ gõ (Telex, VNI…) và bộ gõ không có chế độ; bỏ bố cục bàn phím (ABC, Vietnamese)
        // withParents: thêm cả "bộ gõ mẹ" có chế độ (vd com.apple.inputmethod.VietnameseIM); macOS không cho tắt
        // chế độ cuối cùng khi bộ gõ mẹ còn bật, nên phải tắt cả bộ gõ mẹ
        BOOL parent = [type isEqualToString:(__bridge NSString*)kTISTypeKeyboardInputMethodModeEnabled];
        if (parent && !withParents) continue;
        if (!parent && ![type isEqualToString:(__bridge NSString*)kTISTypeKeyboardInputMode] &&
            ![type isEqualToString:(__bridge NSString*)kTISTypeKeyboardInputMethodWithoutModes])
            continue;
        NSString* sid = (__bridge NSString*)TISGetInputSourceProperty(s, kTISPropertyInputSourceID);
        NSString* bid = (__bridge NSString*)TISGetInputSourceProperty(s, kTISPropertyBundleID);
        if ([sid hasPrefix:kOwnPrefix] || [bid hasPrefix:kOwnPrefix]) continue;  // DhammaKey
        NSArray* langs = (__bridge NSArray*)TISGetInputSourceProperty(s, kTISPropertyInputSourceLanguages);
        BOOL vi = [bid hasPrefix:@"com.apple.inputmethod.VietnameseIM"] ||
                  (langs.count > 0 && [langs[0] isEqualToString:@"vi"]);
        if (vi) [out addObject:(__bridge id)s];
    }
    CFRelease(list);
    return out;
}

static NSArray<NSRunningApplication*>* ViApps(void) {
    NSMutableArray* out = [NSMutableArray array];
    NSArray* known = KnownApps();
    for (NSRunningApplication* a in [[NSWorkspace sharedWorkspace] runningApplications]) {
        if ([a.bundleIdentifier hasPrefix:kOwnPrefix]) continue;
        NSString* n1 = a.localizedName ? Norm(a.localizedName) : @"";
        NSString* n2 = a.bundleURL ? Norm([[a.bundleURL lastPathComponent] stringByDeletingPathExtension]) : @"";
        if ([known containsObject:n1] || [known containsObject:n2]) [out addObject:a];
    }
    return out;
}

std::vector<Item> Find() {
    std::vector<Item> v;
    @autoreleasepool {
        for (id o in ViSources(NO)) {
            TISInputSourceRef s = (__bridge TISInputSourceRef)o;
            Item it;
            it.id = [(__bridge NSString*)TISGetInputSourceProperty(s, kTISPropertyInputSourceID) UTF8String];
            NSString* n = (__bridge NSString*)TISGetInputSourceProperty(s, kTISPropertyLocalizedName);
            it.name = n ? [n UTF8String] : it.id;
            v.push_back(it);
        }
        for (NSRunningApplication* a in ViApps()) {
            Item it;
            it.app = true;
            it.id = a.bundleIdentifier ? [a.bundleIdentifier UTF8String] : "";
            it.name = a.localizedName ? [a.localizedName UTF8String] : it.id;
            v.push_back(it);
        }
    }
    return v;
}

static void SelectDhammaKey(void) {
    NSDictionary* filter = @{(__bridge NSString*)kTISPropertyInputSourceIsEnabled: @YES};
    CFArrayRef list = TISCreateInputSourceList((__bridge CFDictionaryRef)filter, false);
    if (!list) return;
    for (CFIndex i = 0; i < CFArrayGetCount(list); ++i) {
        TISInputSourceRef s = (TISInputSourceRef)CFArrayGetValueAtIndex(list, i);
        NSString* sid = (__bridge NSString*)TISGetInputSourceProperty(s, kTISPropertyInputSourceID);
        CFBooleanRef sel = (CFBooleanRef)TISGetInputSourceProperty(s, kTISPropertyInputSourceIsSelectCapable);
        if ([sid hasPrefix:kOwnPrefix] && sel && CFBooleanGetValue(sel)) { TISSelectInputSource(s); break; }
    }
    CFRelease(list);
}

// Đếm nguồn nhập của DhammaKey đang có trong danh sách (enabledOnly: chỉ đếm cái đã bật)
static int CountOwn(BOOL enabledOnly) {
    int n = 0;
    CFArrayRef list = TISCreateInputSourceList(NULL, true);
    if (!list) return 0;
    for (CFIndex i = 0; i < CFArrayGetCount(list); ++i) {
        TISInputSourceRef s = (TISInputSourceRef)CFArrayGetValueAtIndex(list, i);
        NSString* sid = (__bridge NSString*)TISGetInputSourceProperty(s, kTISPropertyInputSourceID);
        if (![sid hasPrefix:kOwnPrefix]) continue;
        CFBooleanRef en = (CFBooleanRef)TISGetInputSourceProperty(s, kTISPropertyInputSourceIsEnabled);
        if (!enabledOnly || (en && CFBooleanGetValue(en))) ++n;
    }
    CFRelease(list);
    return n;
}

bool EnableDhammaKey() {
    bool any = false;
    // includeAllInstalled = true: lấy cả nguồn đã đăng ký mà chưa bật (TISRegisterInputSource chỉ đăng ký,
    // chưa bật — nên trước đây bước "chọn DhammaKey" không tìm thấy gì và lệnh tắt có thể thất bại âm thầm)
    CFArrayRef list = TISCreateInputSourceList(NULL, true);
    if (list) {
        // Hai lượt: bộ gõ mẹ (kTISTypeKeyboardInputMethod) trước, chế độ (…InputMode) sau, vì macOS không bật
        // được chế độ khi bộ gõ mẹ chưa bật
        for (int pass = 0; pass < 2; ++pass) {
            for (CFIndex i = 0; i < CFArrayGetCount(list); ++i) {
                TISInputSourceRef s = (TISInputSourceRef)CFArrayGetValueAtIndex(list, i);
                NSString* sid = (__bridge NSString*)TISGetInputSourceProperty(s, kTISPropertyInputSourceID);
                if (![sid hasPrefix:kOwnPrefix]) continue;
                NSString* type = (__bridge NSString*)TISGetInputSourceProperty(s, kTISPropertyInputSourceType);
                BOOL isMode = [type isEqualToString:(__bridge NSString*)kTISTypeKeyboardInputMode];
                if (isMode != (pass == 1)) continue;
                if (TISEnableInputSource(s) == noErr) any = true;
            }
        }
        CFRelease(list);
    }
    SelectDhammaKey();
    return any;
}

bool RegisterAndEnableDhammaKey(const char* appPath, int seconds) {
    @autoreleasepool {
        NSURL* url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:appPath]];
        bool launched = false;
        int tries = seconds * 2;
        for (int i = 0; i < tries; ++i) {
            TISRegisterInputSource((__bridge CFURLRef)url);
            if (CountOwn(NO) > 0) {
                EnableDhammaKey();
                if (CountOwn(YES) > 0) return true;
            } else if (i == 4 && !launched) {
                // Sau 2 giây macOS vẫn chưa thấy: mở bộ gõ một lần để hệ thống đọc Info.plist của nó
                launched = true;
                // (launchApplicationAtURL có từ macOS 10.6; openApplicationAtURL chỉ từ 10.15, mà sàn là 10.13)
                [[NSWorkspace sharedWorkspace] launchApplicationAtURL:url
                    options:NSWorkspaceLaunchWithoutActivation | NSWorkspaceLaunchAndHide
                    configuration:@{} error:nil];
            }
            [NSThread sleepForTimeInterval:0.5];
        }
        return CountOwn(YES) > 0;
    }
}

// Nhớ những gì đã tắt để "Bật lại" đúng những thứ đó (NSUserDefaults, nhóm org.dhammaware.dhammakey)
static NSUserDefaults* Defs(void) { return [[NSUserDefaults alloc] initWithSuiteName:@"org.dhammaware.dhammakey"]; }
static NSString* const kOffSources = @"ConflictOffSources";  // mã nguồn nhập đã tắt (bộ gõ mẹ trước, chế độ sau)
static NSString* const kOffNames = @"ConflictOffNames";      // tên hiển thị
static NSString* const kOffApps = @"ConflictOffApps";        // đường dẫn chương trình đã thoát

static void Remember(NSString* key, NSArray* add) {
    NSUserDefaults* d = Defs();
    NSMutableArray* a = [NSMutableArray arrayWithArray:[d arrayForKey:key] ?: @[]];
    for (id x in add) if (![a containsObject:x]) [a addObject:x];
    [d setObject:a forKey:key];
    [d synchronize];
}

static NSString* SourceId(TISInputSourceRef s) {
    return (__bridge NSString*)TISGetInputSourceProperty(s, kTISPropertyInputSourceID);
}

// appleOnly: chỉ tắt nguồn nhập của com.apple.inputmethod.VietnameseIM, bỏ qua chương trình nền của hãng khác.
// killApps: có tắt chương trình gõ tiếng Việt chạy nền không (DisableAppleBuiltIn không tắt, vì cần hỏi trước).
static Result DisableImpl(BOOL appleOnly, BOOL killApps) {
    Result r;
    @autoreleasepool {
        NSArray* modesAll = ViSources(NO);
        NSMutableArray* modes = [NSMutableArray array];
        for (id o in modesAll) {
            if (appleOnly) {
                NSString* bid = (__bridge NSString*)TISGetInputSourceProperty((__bridge TISInputSourceRef)o, kTISPropertyBundleID);
                if (![bid hasPrefix:@"com.apple.inputmethod.VietnameseIM"]) continue;
            }
            [modes addObject:o];
        }
        NSMutableSet* modeIds = [NSMutableSet set];
        for (id o in modes) [modeIds addObject:SourceId((__bridge TISInputSourceRef)o)];
        NSMutableArray* parents = [NSMutableArray array];
        for (id o in ViSources(YES)) {
            NSString* sid = SourceId((__bridge TISInputSourceRef)o);
            if ([modeIds containsObject:sid]) continue;
            if (appleOnly) {
                NSString* bid = (__bridge NSString*)TISGetInputSourceProperty((__bridge TISInputSourceRef)o, kTISPropertyBundleID);
                if (![bid hasPrefix:@"com.apple.inputmethod.VietnameseIM"]) continue;
            }
            [parents addObject:o];
        }
        // QUAN TRỌNG: chuyển sang DhammaKey TRƯỚC khi tắt — macOS có thể từ chối tắt nguồn nhập
        // đang được CHỌN (selected), nên nếu Simple Telex/Telex đang là nguồn hiện tại lúc gọi hàm
        // này (vd. máy mới cài, chưa ai đổi sang DhammaKey) thì lệnh tắt sẽ thất bại âm thầm.
        if (modes.count || parents.count) SelectDhammaKey();
        [NSThread sleepForTimeInterval:0.15];
        // Tắt chế độ trước, bộ gõ mẹ sau; chỉ nhớ lại những cái THỰC SỰ tắt được (kiểm mã trả về)
        NSMutableArray *okIds = [NSMutableArray array], *okNames = [NSMutableArray array];
        for (id o in modes) {
            TISInputSourceRef s = (__bridge TISInputSourceRef)o;
            NSString* n = (__bridge NSString*)TISGetInputSourceProperty(s, kTISPropertyLocalizedName);
            if (TISDisableInputSource(s) == noErr) {
                [okIds addObject:SourceId(s)];
                if (n) [okNames addObject:n];
            }
        }
        for (id o in parents) {
            TISInputSourceRef s = (__bridge TISInputSourceRef)o;
            if (TISDisableInputSource(s) == noErr) [okIds addObject:SourceId(s)];
        }
        if (okIds.count) {
            // Bộ gõ mẹ cần đứng trước chế độ trong danh sách nhớ (RestoreAll bật theo đúng thứ tự này);
            // okIds hiện đang gộp theo thứ tự tắt (chế độ trước, mẹ sau) nên sắp lại cho khớp định dạng cũ.
            NSMutableArray* parentIds = [NSMutableArray array];
            for (id o in parents) {
                NSString* sid = SourceId((__bridge TISInputSourceRef)o);
                if ([okIds containsObject:sid]) [parentIds addObject:sid];
            }
            NSMutableArray* modeIdsOk = [NSMutableArray array];
            for (NSString* sid in okIds) if (![parentIds containsObject:sid]) [modeIdsOk addObject:sid];
            NSMutableArray* ordered = [NSMutableArray arrayWithArray:parentIds];
            [ordered addObjectsFromArray:modeIdsOk];
            Remember(kOffSources, ordered);
            Remember(kOffNames, okNames);
        }
        if (killApps) {
            NSArray<NSRunningApplication*>* apps = ViApps();
            NSMutableArray* paths = [NSMutableArray array];
            for (NSRunningApplication* a in apps) {
                if (a.bundleURL.path) [paths addObject:a.bundleURL.path];
                [a terminate];
            }
            if (paths.count) Remember(kOffApps, paths);
            // Chờ tối đa 3 giây cho chương trình tự thoát; chưa thoát thì buộc thoát
            for (int i = 0; i < 30; ++i) {
                BOOL all = YES;
                for (NSRunningApplication* a in apps) if (!a.terminated) all = NO;
                if (all) break;
                [NSThread sleepForTimeInterval:0.1];
            }
            for (NSRunningApplication* a in apps) {
                if (!a.terminated) [a forceTerminate];
                r.quitApps = true;
            }
            [NSThread sleepForTimeInterval:0.3];
        }
    }
    // Còn sót gì thì báo — chỉ tính loại đã yêu cầu xử lý (appleOnly thì bỏ qua chương trình nền,
    // vì không hề đụng tới chúng; Find() trả về mọi loại nên phải lọc lại ở đây).
    if (appleOnly) {
        // Chỉ báo nguồn nhập CỦA APPLE còn sót. Không tính bộ gõ của hãng khác: chúng không được đụng tới,
        // nên nếu tính vào thì lần thử sau nào cũng "chưa xong" và không bao giờ kết thúc.
        for (id o in ViSources(YES)) {
            TISInputSourceRef s = (__bridge TISInputSourceRef)o;
            NSString* bid = (__bridge NSString*)TISGetInputSourceProperty(s, kTISPropertyBundleID);
            if (![bid hasPrefix:@"com.apple.inputmethod.VietnameseIM"]) continue;
            NSString* n = (__bridge NSString*)TISGetInputSourceProperty(s, kTISPropertyLocalizedName);
            NSString* label = n ?: SourceId(s) ?: @"?";
            r.failed.push_back([label UTF8String]);
        }
    } else {
        for (const Item& it : Find()) {
            if (!killApps && it.app) continue;
            r.failed.push_back(it.name);
        }
    }
    return r;
}

Result DisableAll() { return DisableImpl(NO, YES); }
Result DisableAppleBuiltIn() { return DisableImpl(YES, NO); }

std::vector<std::string> TurnedOff() {
    std::vector<std::string> v;
    @autoreleasepool {
        NSUserDefaults* d = Defs();
        for (NSString* n in [d arrayForKey:kOffNames] ?: @[]) v.push_back([n UTF8String]);
        for (NSString* p in [d arrayForKey:kOffApps] ?: @[])
            v.push_back([[[p lastPathComponent] stringByDeletingPathExtension] UTF8String]);
    }
    return v;
}

std::vector<std::string> RestoreAll() {
    std::vector<std::string> failed;
    @autoreleasepool {
        NSUserDefaults* d = Defs();
        for (NSString* sid in [d arrayForKey:kOffSources] ?: @[]) {  // bộ gõ mẹ trước (đã ghi trước)
            NSDictionary* f = @{(__bridge NSString*)kTISPropertyInputSourceID: sid};
            CFArrayRef list = TISCreateInputSourceList((__bridge CFDictionaryRef)f, true);
            if (!list || CFArrayGetCount(list) == 0 ||
                TISEnableInputSource((TISInputSourceRef)CFArrayGetValueAtIndex(list, 0)) != noErr)
                failed.push_back([sid UTF8String]);
            if (list) CFRelease(list);
        }
        for (NSString* p in [d arrayForKey:kOffApps] ?: @[])
            [[NSWorkspace sharedWorkspace] openURL:[NSURL fileURLWithPath:p]];
        SelectDhammaKey();  // bật lại bộ gõ của Apple có thể làm macOS chuyển sang nó: giữ DhammaKey
        [d removeObjectForKey:kOffSources];
        [d removeObjectForKey:kOffNames];
        [d removeObjectForKey:kOffApps];
        [d synchronize];
    }
    return failed;
}

void OpenLoginItems() {
    NSURL* u = [NSURL URLWithString:@"x-apple.systempreferences:com.apple.LoginItems-Settings.extension"];
    if (@available(macOS 13.0, *)) {
        [[NSWorkspace sharedWorkspace] openURL:u];
    } else {
        [[NSWorkspace sharedWorkspace] openURL:[NSURL fileURLWithPath:@"/System/Library/PreferencePanes/Accounts.prefPane"]];
    }
}

void HideFromDock() {
    [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
}

}  // namespace macconflict
