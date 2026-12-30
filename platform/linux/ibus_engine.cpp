/*
 * SPDX-FileCopyrightText: 2026 Devamanussānaṃ
 * SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
 * Copyright (C) 2026 Devamanussānaṃ. See LICENSE.
 */
// Bộ gõ DhammaKey cho Linux (IBus). Phần xử lý phím nằm ở linux_logic.cpp (không phụ thuộc IBus, có bộ thử);
// tệp này chỉ nối IBus với luật đó: nhận phím, hiện chữ đang soạn, chốt chữ, menu thuộc tính, ô mật khẩu.
// Không ghi lại phím gõ, không dùng mạng. Chạy do ibus-daemon gọi với tham số --ibus.
#include <ibus.h>
#include <signal.h>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include "dk_store.hpp"
#include "linux_logic.hpp"

#define DK_ENGINE_NAME "dhammakey"
#ifndef DK_VERSION
#define DK_VERSION "0.4.0"
#endif
#ifndef DK_SETTINGS_EXE
#define DK_SETTINGS_EXE "dhammakey-settings"
#endif

typedef struct _DkEngine { IBusEngine parent; dklinux::Logic* logic; IBusPropList* props; IBusProperty* items[3]; IBusProperty* styles[6]; IBusProperty* style; gboolean hasPreedit; } DkEngine;
typedef struct _DkEngineClass { IBusEngineClass parent; } DkEngineClass;
static IBusBus* g_bus = nullptr;
static gpointer dk_engine_parent_class = nullptr;
GType dk_engine_get_type(void);
#define DK_ENGINE(o) ((DkEngine*)(o))

// ---- chạy Bảng điều khiển (tham số tuỳ chọn) không chờ ----
static void spawn_settings(const char* a1, const char* a2 = nullptr) {
    pid_t p = fork();
    if (p == 0) {
        setsid();
        if (fork() == 0) { execlp(DK_SETTINGS_EXE, DK_SETTINGS_EXE, a1, a2, (char*)nullptr); _exit(127); }
        _exit(0);
    }
    if (p > 0) waitpid(p, nullptr, 0);
}


static void show_hud(DkEngine* e) {   // popup kính mờ do Bảng điều khiển vẽ (cùng kiểu thông báo cập nhật)
    spawn_settings("--hud", std::to_string(e->logic->method()).c_str());
}

static void update_props(DkEngine* e) {
    int m = e->logic->method();
    const bool viet = m == DK_METHOD_TELEX || m == DK_METHOD_VNI || m == DK_METHOD_VIQR;
    const bool han = m == DK_METHOD_HAN_PINYIN, pali = m == DK_METHOD_PALI_VELTHUIS;
    const bool on[3] = {viet, han, pali};
    for (int i = 0; i < 3; ++i) {
        ibus_property_set_state(e->items[i], on[i] ? PROP_STATE_CHECKED : PROP_STATE_UNCHECKED);
        const bool show_item = i == 1 ? e->logic->hanAvailable()
                             : on[i] || (i == 0 ? e->logic->vietEnabled() : e->logic->paliEnabled());
        ibus_property_set_visible(e->items[i], show_item);
        ibus_engine_update_property(IBUS_ENGINE(e), e->items[i]);
    }
    // "Kiểu gõ: …" đổi theo ngôn ngữ đang chọn (đang tắt thì theo tiếng Việt)
    const int v = viet ? m : e->logic->lastViet();
    const bool trad = e->logic->hanTraditional();
    const std::string label = std::string("Kiểu gõ: ") +
        (han ? (trad ? "Phồn thể 漢字" : "Giản thể 汉字") : pali ? "Velthuis" :
         v == DK_METHOD_VNI ? "VNI" : v == DK_METHOD_VIQR ? "VIQR" : "Telex");
    ibus_property_set_label(e->style, ibus_text_new_from_string(label.c_str()));
    // s1–s3: Telex, VNI, VIQR; s4: Velthuis; s5, s6: Giản thể, Phồn thể
    const bool show[6] = {!han && !pali, !han && !pali, !han && !pali, pali, han, han};
    const bool sel[6] = {v == DK_METHOD_TELEX, v == DK_METHOD_VNI, v == DK_METHOD_VIQR, true, !trad, trad};
    for (int i = 0; i < 6; ++i) {
        ibus_property_set_visible(e->styles[i], show[i]);
        ibus_property_set_state(e->styles[i], show[i] && sel[i] ? PROP_STATE_CHECKED : PROP_STATE_UNCHECKED);
        ibus_engine_update_property(IBUS_ENGINE(e), e->styles[i]);
    }
    ibus_property_set_visible(e->style, viet || han);   // Pāli và tiếng Anh không có kiểu gõ phụ để chọn
    ibus_engine_update_property(IBUS_ENGINE(e), e->style);
}

static void show_candidates(DkEngine* e, const dklinux::Result& r) {   // bảng chọn chữ Hán của IBus
    IBusEngine* eng = IBUS_ENGINE(e);
    if (r.candidates.empty()) { ibus_engine_hide_lookup_table(eng); ibus_engine_hide_auxiliary_text(eng); return; }
    IBusLookupTable* table = ibus_lookup_table_new(9, 0, FALSE, FALSE);
    for (auto& c : r.candidates) ibus_lookup_table_append_candidate(table, ibus_text_new_from_string(c.c_str()));
    ibus_engine_update_lookup_table(eng, table, TRUE);
    const std::string aux = r.preedit + "   " + std::to_string(r.page + 1) + "/" + std::to_string(r.pages);
    ibus_engine_update_auxiliary_text(eng, ibus_text_new_from_string(aux.c_str()), TRUE);
}

static void apply(DkEngine* e, const dklinux::Result& r) {
    if (!r.commit.empty()) { IBusText* t = ibus_text_new_from_string(r.commit.c_str()); ibus_engine_commit_text(IBUS_ENGINE(e), t); }
    if (r.preeditChanged) {
        if (r.preedit.empty()) ibus_engine_hide_preedit_text(IBUS_ENGINE(e));
        else {
            IBusText* t = ibus_text_new_from_string(r.preedit.c_str());
            ibus_text_append_attribute(t, IBUS_ATTR_TYPE_UNDERLINE, IBUS_ATTR_UNDERLINE_SINGLE, 0, (gint)g_utf8_strlen(r.preedit.c_str(), -1));
            ibus_engine_update_preedit_text_with_mode(IBUS_ENGINE(e), t, (guint)g_utf8_strlen(r.preedit.c_str(), -1), TRUE, IBUS_ENGINE_PREEDIT_COMMIT);
        }
    }
    if (r.candidatesChanged) show_candidates(e, r);
    if (r.methodChanged) { update_props(e); show_hud(e); }
    if (r.hud >= 0) spawn_settings("--hud", std::to_string(r.hud).c_str());
}

static gboolean dk_process_key_event(IBusEngine* eng, guint keyval, guint keycode, guint state) {
    DkEngine* e = DK_ENGINE(eng);
    dklinux::Result r = e->logic->key(keyval, keycode, state);
    apply(e, r);
    return r.handled ? TRUE : FALSE;
}
static void dk_focus_in(IBusEngine* eng) {
    DkEngine* e = DK_ENGINE(eng);
    e->logic->loadSettings();            // Bảng điều khiển có thể vừa đổi cài đặt
    e->logic->reset();
    ibus_engine_register_properties(eng, e->props);
    update_props(e);
}
static void dk_focus_out(IBusEngine* eng) { DkEngine* e = DK_ENGINE(eng); apply(e, e->logic->commitNow()); }
static void dk_reset(IBusEngine* eng) {
    DK_ENGINE(eng)->logic->reset(); ibus_engine_hide_preedit_text(eng); ibus_engine_hide_lookup_table(eng); ibus_engine_hide_auxiliary_text(eng);
}
static void dk_candidate_clicked(IBusEngine* eng, guint index, guint, guint) { apply(DK_ENGINE(eng), DK_ENGINE(eng)->logic->hanSelect((int)index)); }
static void dk_page_up(IBusEngine* eng) { apply(DK_ENGINE(eng), DK_ENGINE(eng)->logic->hanFlip(-1)); }
static void dk_page_down(IBusEngine* eng) { apply(DK_ENGINE(eng), DK_ENGINE(eng)->logic->hanFlip(+1)); }
static void dk_enable(IBusEngine*) {}
static void dk_disable(IBusEngine* eng) { DkEngine* e = DK_ENGINE(eng); apply(e, e->logic->commitNow()); }
static void dk_set_content_type(IBusEngine* eng, guint purpose, guint) { DK_ENGINE(eng)->logic->setPurpose((int)purpose); }
static void dk_property_activate(IBusEngine* eng, const gchar* name, guint state) {
    DkEngine* e = DK_ENGINE(eng); std::string n = name;
    if (n == "settings") { spawn_settings(""); return; }
    if (state != PROP_STATE_CHECKED) return;
    if (n == "viet") apply(e, e->logic->setMethod(e->logic->lastViet()));
    else if (n == "han") apply(e, e->logic->setMethod(DK_METHOD_HAN_PINYIN));
    else if (n == "pali" || n == "s4") apply(e, e->logic->setMethod(DK_METHOD_PALI_VELTHUIS));
    else if (n == "s1") apply(e, e->logic->setMethod(DK_METHOD_TELEX));
    else if (n == "s2") apply(e, e->logic->setMethod(DK_METHOD_VNI));
    else if (n == "s3") apply(e, e->logic->setMethod(DK_METHOD_VIQR));
    else if (n == "s5" || n == "s6") { e->logic->setHanTraditional(n == "s6"); update_props(e); }
}

static IBusProperty* mk(const char* key, const char* label, IBusPropType type, const char* tip) {
    IBusText* l = ibus_text_new_from_string(label); IBusText* t = ibus_text_new_from_string(tip);
    return ibus_property_new(key, type, l, "", t, TRUE, TRUE, PROP_STATE_UNCHECKED, nullptr);
}

static void dk_engine_init(DkEngine* e) {
    e->logic = new dklinux::Logic();
    e->props = ibus_prop_list_new(); g_object_ref_sink(e->props);
    // Mỗi ngôn ngữ một dòng, kiểu gõ phụ trong một danh sách (mẫu duyệt 29/12/2026)
    const char* langs[3][3] = {{"viet", "Tiếng Việt", "Ctrl+Shift+Space: đổi kiểu gõ"},
                               {"han", "Tiếng Hoa · Beta", "Gõ pinyin ra chữ Hán"},
                               {"pali", "Pāli và Sanskrit", "Ctrl+Shift+P"}};
    for (int i = 0; i < 3; ++i) {
        e->items[i] = mk(langs[i][0], langs[i][1], PROP_TYPE_RADIO, langs[i][2]);
        g_object_ref_sink(e->items[i]);
        ibus_prop_list_append(e->props, e->items[i]);
    }
    const char* names[6] = {"Telex", "VNI", "VIQR", "Velthuis", "Giản thể 汉字", "Phồn thể 漢字"};
    IBusPropList* list = ibus_prop_list_new();
    for (int i = 0; i < 6; ++i) {
        char key[4]; snprintf(key, sizeof key, "s%d", i + 1);
        e->styles[i] = mk(key, names[i], PROP_TYPE_RADIO, names[i]);
        g_object_ref_sink(e->styles[i]);
        ibus_prop_list_append(list, e->styles[i]);
    }
    e->style = mk("style", "Kiểu gõ: Telex", PROP_TYPE_MENU, "Kiểu gõ của ngôn ngữ đang chọn");
    g_object_ref_sink(e->style);
    ibus_property_set_sub_props(e->style, list);
    ibus_prop_list_append(e->props, e->style);
    ibus_prop_list_append(e->props, mk("settings", "Bảng điều khiển DhammaKey…", PROP_TYPE_NORMAL, "settings"));
}
static void dk_engine_finalize(GObject* o) {
    DkEngine* e = DK_ENGINE(o);
    delete e->logic; e->logic = nullptr;
    G_OBJECT_CLASS(dk_engine_parent_class)->finalize(o);
}
static void dk_engine_class_init(DkEngineClass* k) {
    dk_engine_parent_class = g_type_class_peek_parent(k);
    G_OBJECT_CLASS(k)->finalize = dk_engine_finalize;
    IBusEngineClass* c = IBUS_ENGINE_CLASS(k);
    c->process_key_event = dk_process_key_event; c->focus_in = dk_focus_in; c->focus_out = dk_focus_out; c->reset = dk_reset;
    c->candidate_clicked = dk_candidate_clicked; c->page_up = dk_page_up; c->page_down = dk_page_down;
    c->enable = dk_enable; c->disable = dk_disable; c->set_content_type = dk_set_content_type; c->property_activate = dk_property_activate;
}
GType dk_engine_get_type(void) {
    static GType t = 0;
    if (!t) {
        static const GTypeInfo info = {sizeof(DkEngineClass), nullptr, nullptr, reinterpret_cast<GClassInitFunc>(dk_engine_class_init), nullptr, nullptr,
                                       sizeof(DkEngine), 0, reinterpret_cast<GInstanceInitFunc>(dk_engine_init), nullptr};
        t = g_type_register_static(IBUS_TYPE_ENGINE, "DhammaKeyEngine", &info, (GTypeFlags)0);
    }
    return t;
}

int main(int argc, char** argv) {
    bool launched = false;
    for (int i = 1; i < argc; ++i) if (std::string(argv[i]) == "--ibus") launched = true;
    if (argc > 1 && std::string(argv[1]) == "--version") { printf("DhammaKey IBus %s\n", DK_VERSION); return 0; }
    ibus_init();
    g_bus = ibus_bus_new();
    if (!ibus_bus_is_connected(g_bus)) { fprintf(stderr, "DhammaKey: không nối được IBus (ibus-daemon chưa chạy?)\n"); return 1; }
    g_signal_connect(g_bus, "disconnected", G_CALLBACK(+[](IBusBus*, gpointer) { exit(0); }), nullptr);
    IBusFactory* factory = ibus_factory_new(ibus_bus_get_connection(g_bus));
    g_object_ref_sink(factory);
    ibus_factory_add_engine(factory, DK_ENGINE_NAME, dk_engine_get_type());
    if (launched) ibus_bus_request_name(g_bus, "org.dhammaware.DhammaKey", 0);
    else {   // chạy tay để thử: tự đăng ký thành phần
        IBusComponent* comp = ibus_component_new("org.dhammaware.DhammaKey", "DhammaKey", DK_VERSION, "PolyForm-Noncommercial-1.0.0",
                                                 "DhammaWare", "https://dhammaware.org", "", "dhammakey");
        IBusEngineDesc* d = ibus_engine_desc_new(DK_ENGINE_NAME, "DhammaKey", "DhammaKey — Telex, VNI, VIQR, Pāli", "vi", "PolyForm-Noncommercial-1.0.0",
                                                 "DhammaWare", "dhammakey", "default");
        ibus_component_add_engine(comp, d);
        ibus_bus_register_component(g_bus, comp);
    }
    ibus_main();
    return 0;
}
