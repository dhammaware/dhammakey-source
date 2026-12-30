// SPDX-FileCopyrightText: 2026 Devamanussānaṃ
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
// Chương trình chính của "Uninstall DhammaKey.app".
//  - Không đối số: chạy gocai.sh (hộp thoại xác nhận, gỡ phần của người dùng, rồi gọi lại chính nó với --admin).
//  - --admin "<lời nhắc>" "<lệnh sh>": xin quyền quản trị bằng hộp thoại hệ thống mang tên và biểu tượng của ứng dụng này
//    (không còn "osascript wants to make changes"), rồi chạy lệnh với quyền root.
// Mã thoát --admin: 0 xong, 2 người dùng huỷ/không cấp quyền, 3 hệ thống không cho dùng giao diện này (gocai.sh dùng osascript thay).
#include <Security/Authorization.h>
#include <Security/AuthorizationTags.h>
#include <dlfcn.h>
#include <libgen.h>
#include <limits.h>
#include <mach-o/dyld.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef OSStatus (*ExecFn)(AuthorizationRef, const char*, AuthorizationFlags, char* const*, FILE**);

static int admin(const char* prompt, const char* cmd) {
    AuthorizationRef ref = NULL;
    if (AuthorizationCreate(NULL, kAuthorizationEmptyEnvironment, kAuthorizationFlagDefaults, &ref) != errAuthorizationSuccess) return 3;
    AuthorizationItem item = {kAuthorizationRightExecute, 0, NULL, 0};
    AuthorizationRights rights = {1, &item};
    AuthorizationItem envItem = {kAuthorizationEnvironmentPrompt, strlen(prompt), (void*)prompt, 0};
    AuthorizationEnvironment env = {1, &envItem};
    OSStatus st = AuthorizationCopyRights(ref, &rights, &env,
        kAuthorizationFlagInteractionAllowed | kAuthorizationFlagExtendRights | kAuthorizationFlagPreAuthorize, NULL);
    if (st != errAuthorizationSuccess) { AuthorizationFree(ref, kAuthorizationFlagDefaults); return st == errAuthorizationCanceled ? 2 : 3; }
    ExecFn fn = (ExecFn)dlsym(RTLD_DEFAULT, "AuthorizationExecuteWithPrivileges");
    if (!fn) { AuthorizationFree(ref, kAuthorizationFlagDefaults); return 3; }
    char* args[] = {"-c", (char*)cmd, NULL};
    FILE* pipe = NULL;
    st = fn(ref, "/bin/sh", kAuthorizationFlagDefaults, args, &pipe);
    int rc = (st == errAuthorizationSuccess) ? 0 : 3;
    if (pipe) { char buf[256]; while (fread(buf, 1, sizeof buf, pipe) > 0) {} fclose(pipe); }
    AuthorizationFree(ref, kAuthorizationFlagDefaults);
    return rc;
}

int main(int argc, char** argv) {
    if (argc >= 4 && strcmp(argv[1], "--admin") == 0) return admin(argv[2], argv[3]);
    char exe[PATH_MAX]; uint32_t n = sizeof exe;
    if (_NSGetExecutablePath(exe, &n) != 0) return 1;
    char real[PATH_MAX]; if (!realpath(exe, real)) return 1;
    char dir[PATH_MAX]; strncpy(dir, dirname(real), sizeof dir - 1); dir[sizeof dir - 1] = 0;
    char script[PATH_MAX]; snprintf(script, sizeof script, "%s/../Resources/gocai.sh", dir);
    setenv("GOCAI_BIN", real, 1);
    execl("/bin/bash", "bash", script, (char*)NULL);
    return 1;
}
