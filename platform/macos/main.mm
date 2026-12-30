/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

// main.mm - điểm vào của bộ gõ macOS (InputMethodKit). Khung đầu tiên, CHƯA thử trên máy thật.
#import <Cocoa/Cocoa.h>
#import <InputMethodKit/InputMethodKit.h>

int main(int, const char*[]) {
    @autoreleasepool {
        NSString* conn = [[NSBundle mainBundle] infoDictionary][@"InputMethodConnectionName"];
        if (!conn) { NSLog(@"DhammaKey: thiếu InputMethodConnectionName trong Info.plist"); return 1; }
        static IMKServer* server = nil;
        server = [[IMKServer alloc] initWithName:conn bundleIdentifier:[[NSBundle mainBundle] bundleIdentifier]];
        [[NSApplication sharedApplication] run];
    }
    return 0;
}
