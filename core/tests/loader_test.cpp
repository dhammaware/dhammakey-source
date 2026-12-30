// SPDX-FileCopyrightText: 2026 Devamanussānaṃ
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
// Thử vỏ nạp lõi (core/loader): in "patched=<phiên bản hoặc rỗng> core=<dk_version> out=<kết quả gõ 'aa' bằng Telex>".
#include "dhammakey.h"
#include "dk_core_shim.h"
#include <cstdio>
int main() {
    dk_engine* e = dk_engine_new();          // (macro) = dkx_engine_new
    dk_set_option(e, DK_OPT_METHOD, DK_METHOD_TELEX);
    dk_result r{};
    dk_process_key(e, 'a', 0, &r);
    dk_process_key(e, 'a', 0, &r);
    std::printf("patched=%s core=%s out=%s\n", dkx_patched_version(), dk_version(), r.preedit ? r.preedit : "");
    dk_engine_free(e);
    return 0;
}
