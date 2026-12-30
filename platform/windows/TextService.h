/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */

#pragma once
#include "Globals.h"
#include "dhammakey.h"
#include "dhammakey_han.h"
#include "dk_core_shim.h"
#include <string>

class LangBarButton;

// Bộ gõ TSF: nhận phím, gửi vào lõi, hiển thị chữ đang gõ bằng composition.
class TextService : public ITfTextInputProcessorEx,
                    public ITfKeyEventSink,
                    public ITfCompositionSink,
                    public ITfThreadMgrEventSink {
public:
    TextService();
    ~TextService();

    // IUnknown
    STDMETHODIMP QueryInterface(REFIID riid, void** ppv) override;
    STDMETHODIMP_(ULONG) AddRef() override;
    STDMETHODIMP_(ULONG) Release() override;

    // ITfTextInputProcessor(Ex)
    STDMETHODIMP Activate(ITfThreadMgr* tm, TfClientId cid) override { return ActivateEx(tm, cid, 0); }
    STDMETHODIMP ActivateEx(ITfThreadMgr* tm, TfClientId cid, DWORD flags) override;
    STDMETHODIMP Deactivate() override;

    // ITfKeyEventSink
    STDMETHODIMP OnSetFocus(BOOL) override { return S_OK; }
    STDMETHODIMP OnTestKeyDown(ITfContext* ctx, WPARAM wp, LPARAM lp, BOOL* eaten) override;
    STDMETHODIMP OnKeyDown(ITfContext* ctx, WPARAM wp, LPARAM lp, BOOL* eaten) override;
    STDMETHODIMP OnTestKeyUp(ITfContext* ctx, WPARAM wp, LPARAM lp, BOOL* eaten) override;
    STDMETHODIMP OnKeyUp(ITfContext*, WPARAM, LPARAM, BOOL* eaten) override { *eaten = FALSE; return S_OK; }
    STDMETHODIMP OnPreservedKey(ITfContext* ctx, REFGUID guid, BOOL* eaten) override;

    // ITfCompositionSink
    STDMETHODIMP OnCompositionTerminated(TfEditCookie ec, ITfComposition* comp) override;

    // ITfThreadMgrEventSink — đổi cửa sổ thì chốt chữ đang gõ
    STDMETHODIMP OnInitDocumentMgr(ITfDocumentMgr*) override { return S_OK; }
    STDMETHODIMP OnUninitDocumentMgr(ITfDocumentMgr*) override { return S_OK; }
    STDMETHODIMP OnSetFocus(ITfDocumentMgr* focus, ITfDocumentMgr* prev) override;
    STDMETHODIMP OnPushContext(ITfContext*) override { return S_OK; }
    STDMETHODIMP OnPopContext(ITfContext*) override { return S_OK; }

    // Gọi từ edit session
    HRESULT DoUpdate(TfEditCookie ec, ITfContext* ctx, const std::wstring& text, bool finish);

    // Gọi từ biểu tượng ở khay hệ thống
    int Method();
    void ChooseMethod(int method);
    int Charset();                 // bảng mã đang dùng (DK_CHARSET_*) — 0.3.20
    bool HanTraditional() const { return hanTrad_; }
    bool HanAscii() const { return hanOn_ && hanAscii_; }   // đang tạm gõ tiếng Anh trong kiểu Hán
    void ChooseHanScript(bool traditional);   // Giản thể / Phồn thể từ menu khay
    int LastVietMethod() const { return lastMethod_; }
    void ChooseCharset(int cs);    // đổi bảng mã từ menu khay, lưu registry cho mọi ứng dụng
    int ResumeMethod();     // kiểu sẽ trở về khi đang gõ tiếng Anh
    int NextMethod();       // kiểu kế tiếp trong vòng Việt → Pāli → Hoa → Anh
    void CycleFromTray();   // bấm trái biểu tượng khay
    bool HasConflict() const { return !conflictName_.empty(); }
    bool HanMenuVisible() const;   // mục "Hán (Pinyin) · Beta" chỉ hiện khi bật cờ thử nghiệm và có bảng dữ liệu
    bool VietEnabled() const { return vietOn_; }
    bool PaliEnabled() const { return paliOn_; }
    int Guard() const { return guard_; }   // guard::Kind — ô đang tạm tắt gõ dấu (0.3.23)
    const std::wstring& ConflictName() const { return conflictName_; }

private:
    LONG refs_ = 1;
    ITfThreadMgr* tm_ = nullptr;
    TfClientId cid_ = TF_CLIENTID_NULL;
    DWORD tmSinkCookie_ = TF_INVALID_COOKIE;
    ITfComposition* comp_ = nullptr;
    dk_engine* eng_ = nullptr;
    int lastMethod_ = DK_METHOD_TELEX;
    int lastOn_ = DK_METHOD_TELEX;   // kiểu đang gõ trước khi chuyển sang Anh (Ctrl+` bật lại đúng kiểu này)
    LangBarButton* lb_ = nullptr;
    std::wstring conflictName_;          // bộ gõ khác đang chạy (UniKey…), "" nếu không có
    ULONGLONG lastConflictCheck_ = 0;
    // Tự tắt gõ dấu (0.3.23): loại ô hiện tại + bộ nhớ tạm để không hỏi lại ở mỗi phím
    int guard_ = 0;
    ITfContext* guardCtx_ = nullptr;     // chỉ so con trỏ, không giữ tham chiếu
    ULONGLONG guardTick_ = 0;
    bool guardUnsure_ = false;           // MSAA chưa trả lời được (0.3.27)
    bool guardPassword_ = true, guardUrl_ = true, guardConsole_ = true, guardAscii_ = true;

    // Bộ gõ Hán (Pinyin, Beta): mô-đun core/src/han, bảng nằm trong tài nguyên của DLL. Chỉ chạy khi hanOn_.
    dk_han* han_ = nullptr;
    bool hanOn_ = false;        // đang ở kiểu gõ Hán (engine vẫn giữ một kiểu Việt để phím Alt Pāli dùng được)
    bool hanBeta_ = false;      // cờ thử nghiệm HKCU\Software\DhammaKey\HanBeta = 1
    bool vietOn_ = true, paliOn_ = true;   // ngôn ngữ đang bật (Bảng điều khiển)
    bool hanTrad_ = false;      // HanTraditional = 1: chữ Phồn
    bool hanAscii_ = false;     // nhấn nhả Shift: tạm gõ tiếng Anh
    DWORD shiftDownAt_ = 0;     // lúc Shift được nhấn một mình, 0: không chờ
    void TrackShift(WPARAM wp, LPARAM lp);
    bool HanEnsure();
    bool HanComposing() const;
    STDMETHODIMP HanTestKey(ITfContext* ctx, WPARAM wp, LPARAM lp, BOOL* eaten);
    STDMETHODIMP HanKeyDown(ITfContext* ctx, WPARAM wp, LPARAM lp, BOOL* eaten);
    void HanFeed(ITfContext* ctx, uint32_t ch);
    void HanSelect(ITfContext* ctx, int index);
    void HanCommitRaw(ITfContext* ctx);
    void HanCancel(ITfContext* ctx);
    void HanFlip(ITfContext* ctx, int delta);
    void HanRefresh(ITfContext* ctx);
    void HanShowWindow(ITfContext* ctx);
    bool CompositionRect(ITfContext* ctx, RECT* rc);

    void LoadSettings();
    void SaveMethod();
    bool TranslateKey(WPARAM wp, LPARAM lp, uint32_t& ch, uint32_t& flags);
    void Update(ITfContext* ctx, const char* utf8, bool finish);
    void CommitIfComposing(ITfContext* ctx);
    void CommitFromUI(ITfContext* ctx);
    void ApplyMethod(int next);
    void SyncMethodFromRegistry();
    ITfContext* FocusContext();
    void CheckConflict();
    int UpdateGuard(ITfContext* ctx, bool force);
    int ReadInputScopeGuard(ITfContext* ctx);
};
