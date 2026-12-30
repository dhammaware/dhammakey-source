/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
// mac_store.mm - đọc/ghi cài đặt DhammaKey trên macOS (NSUserDefaults, nhóm org.dhammaware.dhammakey).
// Bộ gõ (platform/macos) đọc cùng nhóm này mỗi lần được kích hoạt.
#import <Foundation/Foundation.h>
#import <Carbon/Carbon.h>
#include <cstdio>
#include "MacConflict.h"

static NSUserDefaults* Defs(void) { return [[NSUserDefaults alloc] initWithSuiteName:@"org.dhammaware.dhammakey"]; }

extern "C" int dk_mac_get(const char* name, int def) {
    NSString* k = [NSString stringWithUTF8String:name];
    NSUserDefaults* d = Defs();
    return [d objectForKey:k] ? (int)[d integerForKey:k] : def;
}

extern "C" void dk_mac_set(const char* name, int value) {
    NSUserDefaults* d = Defs();
    [d setInteger:value forKey:[NSString stringWithUTF8String:name]];
    [d synchronize];
}

// Đăng ký + bật + chọn DhammaKey (TISRegisterInputSource, rồi bật và chọn). Trả 0 nếu thấy nguồn nhập của DhammaKey.
extern "C" int dk_mac_register_input(void) {
    @autoreleasepool {
        // Cài theo người dùng (~/Library/Input Methods) hoặc theo hệ thống (/Library/Input Methods, gói .pkg)
        NSString* path = [NSHomeDirectory() stringByAppendingPathComponent:@"Library/Input Methods/DhammaKey.app"];
        if (![[NSFileManager defaultManager] fileExistsAtPath:path]) path = @"/Library/Input Methods/DhammaKey.app";
        NSURL* u = [NSURL fileURLWithPath:path];
        TISRegisterInputSource((__bridge CFURLRef)u);
        bool ok = macconflict::EnableDhammaKey();
        printf(ok ? "DhammaKey đã được đăng ký và bật.\n" : "Chưa thấy DhammaKey trong Nguồn nhập (hãy đăng xuất rồi đăng nhập lại).\n");
        return ok ? 0 : 1;
    }
}
