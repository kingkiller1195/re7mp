// (13.207) THE PAGE "Voice chat" and what starts and stops it (voice_win.hpp). Included by gui_win.cpp after make().
VoiceChat g_voice;
std::array<uint64_t, 3> g_voice_rows{};  // whose volume each row of the page is
std::wstring g_voice_said;
std::map<uint64_t, int> g_voice_percent;  // (13.208) everyone's own volume, by the page or by a click on the sign in the lobby. Until the launcher is closed

constexpr int kVoicePercent[] = {0, 25, 50, 75, 100, 150, 200};
int voice_pick(int id) { return static_cast<int>(SendDlgItemMessageW(g.hwnd, id, CB_GETCURSEL, 0, 0)); }
void voice_choose(int id, int i) { SendDlgItemMessageW(g.hwnd, id, CB_SETCURSEL, static_cast<WPARAM>(i), 0); }

VoiceSettings voice_now() {
    VoiceSettings s;
    s.on = IsDlgButtonChecked(g.hwnd, IDC_VO_ON) == BST_CHECKED;
    s.open_mic = voice_pick(IDC_VO_MODE) == 1;
    s.key = voice_keys()[static_cast<size_t>(std::clamp(voice_pick(IDC_VO_KEY), 0, static_cast<int>(voice_keys().size()) - 1))].vk;
    s.reach = std::max(0, voice_pick(IDC_VO_REACH));
    s.way = static_cast<VoiceWay>(std::clamp(voice_pick(IDC_VO_WAY), 0, 2));
    if (const int m = voice_pick(IDC_VO_MIC); m > 0) {
        wchar_t name[300] = L"";
        if (SendDlgItemMessageW(g.hwnd, IDC_VO_MIC, CB_GETLBTEXTLEN, static_cast<WPARAM>(m), 0) < 299) SendDlgItemMessageW(g.hwnd, IDC_VO_MIC, CB_GETLBTEXT, static_cast<WPARAM>(m), reinterpret_cast<LPARAM>(name));
        s.mic = name;
    }
    s.volume = kVoicePercent[std::clamp(voice_pick(IDC_VO_VOLUME), 0, static_cast<int>(std::size(kVoicePercent)) - 1)];
    return s;
}
void voice_save() {
    const std::wstring p = ini_path();
    const VoiceSettings s = voice_now();
    const auto put_int = [&](const wchar_t* k, int v) { WritePrivateProfileStringW(L"re7mp", k, std::to_wstring(v).c_str(), p.c_str()); };
    put_int(L"voice", s.on), put_int(L"voice_open", s.open_mic), put_int(L"voice_key", s.key), put_int(L"voice_reach", s.reach), put_int(L"voice_volume", s.volume), put_int(L"voice_way", static_cast<int>(s.way));
    WritePrivateProfileStringW(L"re7mp", L"voice_mic", s.mic.c_str(), p.c_str());
}
void voice_fill_microphones() {  // the one that was chosen stays chosen, also while it is not plugged in
    wchar_t was[300] = L"";
    GetPrivateProfileStringW(L"re7mp", L"voice_mic", L"", was, 300, ini_path().c_str());
    const auto add = [](const std::wstring& t) { SendDlgItemMessageW(g.hwnd, IDC_VO_MIC, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(t.c_str())); };
    std::vector<std::wstring> all = voice_microphones();
    if (was[0] && std::find(all.begin(), all.end(), was) == all.end()) all.push_back(was);
    SendDlgItemMessageW(g.hwnd, IDC_VO_MIC, CB_RESETCONTENT, 0, 0);
    add(L"The one Windows uses");
    for (const auto& m : all) add(m);
    int at = 0;
    for (size_t i = 0; i < all.size(); ++i) if (was[0] && all[i] == was) at = static_cast<int>(i) + 1;
    voice_choose(IDC_VO_MIC, at);
}

void voice_make_page() {
    const DWORD list = CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP;
    make(L"BUTTON", L"Voice chat", BS_OWNERDRAW | WS_TABSTOP, 0, 0, 0, 10, 10, IDC_NAV_VOICE);
    make(L"BUTTON", L"Talk to the others over your microphone", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 0, 0, 10, 10, IDC_VO_ON);
    make(L"STATIC", L"They hear you from where you stand in the game. Your microphone stays off until this is ticked. Everybody needs this version.", 0, 0, 0, 0, 10, 10, IDC_VO_NOTE);
    const struct { int lbl, id; const wchar_t* text; } rows[] = {{IDC_VO_MODE_L, IDC_VO_MODE, L"Talk:"}, {IDC_VO_KEY_L, IDC_VO_KEY, L"Key:"}, {IDC_VO_MIC_L, IDC_VO_MIC, L"Microphone:"}, {IDC_VO_WAY_L, IDC_VO_WAY, L"Direction:"},
                 {IDC_VO_REACH_L, IDC_VO_REACH, L"Voices carry:"}, {IDC_VO_VOLUME_L, IDC_VO_VOLUME, L"Volume:"}, {IDC_VO_TEST_L, IDC_VO_TEST, L"Try it:"}};
    for (const auto& r : rows) {
        make(L"STATIC", r.text, 0, 0, 0, 0, 10, 10, r.lbl);
        make(L"COMBOBOX", L"", list, 0, 0, 0, 10, 220, r.id);
    }
    const auto add = [&](int id, const std::wstring& t) { SendDlgItemMessageW(g.hwnd, id, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(t.c_str())); };
    add(IDC_VO_MODE, L"Only while I hold the key");
    add(IDC_VO_MODE, L"Always (wear headphones)");
    for (const auto& k : voice_keys()) add(IDC_VO_KEY, k.name);
    for (const auto& r : voice_reaches()) add(IDC_VO_REACH, r.name);
    const auto percents = [&](int id) { for (const int v : kVoicePercent) add(id, v == 0 ? std::wstring(L"Muted") : std::to_wstring(v) + L" %"); };
    percents(IDC_VO_VOLUME);
    for (const wchar_t* t : {L"Headphones: all around you", L"Loudspeakers: left and right", L"None"}) add(IDC_VO_WAY, t);
    for (const wchar_t* t : {L"Off", L"Hear yourself", L"Hear yourself walking around you"}) add(IDC_VO_TEST, t);
    voice_choose(IDC_VO_TEST, 0);
    make(L"STATIC", L"", 0, 0, 0, 0, 10, 10, IDC_VO_SAYS);
    for (int i = 0; i < 3; ++i) {
        make(L"STATIC", L"", SS_ENDELLIPSIS, 0, 0, 0, 10, 10, IDC_VO_WHO + i);
        make(L"COMBOBOX", L"", list, 0, 0, 0, 10, 220, IDC_VO_WHO_VOL + i);
        percents(IDC_VO_WHO_VOL + i);
        voice_choose(IDC_VO_WHO_VOL + i, 4);
    }
    const std::wstring p = ini_path();
    const auto num = [&](const wchar_t* k, int d) { return static_cast<int>(GetPrivateProfileIntW(L"re7mp", k, d, p.c_str())); };
    const VoiceSettings d;
    voice_choose(IDC_VO_WAY, std::clamp(num(L"voice_way", 0), 0, 2));
    voice_fill_microphones();
    CheckDlgButton(g.hwnd, IDC_VO_ON, num(L"voice", 0) == 1 ? BST_CHECKED : BST_UNCHECKED);
    voice_choose(IDC_VO_MODE, num(L"voice_open", 0) == 1 ? 1 : 0);
    int at = 0;
    for (size_t i = 0; i < voice_keys().size(); ++i) if (voice_keys()[i].vk == num(L"voice_key", d.key)) at = static_cast<int>(i);
    voice_choose(IDC_VO_KEY, at);
    voice_choose(IDC_VO_REACH, std::clamp(num(L"voice_reach", d.reach), 0, static_cast<int>(voice_reaches().size()) - 1));
    at = 4;
    for (size_t i = 0; i < std::size(kVoicePercent); ++i) if (kVoicePercent[i] == num(L"voice_volume", d.volume)) at = static_cast<int>(i);
    voice_choose(IDC_VO_VOLUME, at);
}

void voice_place_page() {
    using namespace shell;
    constexpr int W = kRight - kX;
    put(IDC_VO_ON, kPageVoice, kX, 118, 420, 22);
    put(IDC_VO_NOTE, kPageVoice, kX, 144, W, 38, A_W);
    const int left[][2] = {{IDC_VO_MODE_L, IDC_VO_MODE}, {IDC_VO_KEY_L, IDC_VO_KEY}, {IDC_VO_MIC_L, IDC_VO_MIC}, {IDC_VO_WAY_L, IDC_VO_WAY}, {IDC_VO_REACH_L, IDC_VO_REACH}, {IDC_VO_VOLUME_L, IDC_VO_VOLUME}, {IDC_VO_TEST_L, IDC_VO_TEST}};
    for (int i = 0; i < 7; ++i) {
        put(left[i][0], kPageVoice, kX, 198 + i * 36, 100, 20);
        put(left[i][1], kPageVoice, kX + 104, 194 + i * 36, 260, 220);
    }
    put(IDC_VO_SAYS, kPageVoice, kX, 458, W, 20, A_W);
    for (int i = 0; i < 3; ++i) {
        put(IDC_VO_WHO + i, kPageVoice, kX + 410, 198 + i * 36, 220, 20);
        put(IDC_VO_WHO_VOL + i, kPageVoice, kX + 640, 194 + i * 36, 114, 220);
    }
}

// Running while there is somebody to talk to, or for the test. Not in splitscreen (one room) and not with Ethan's friend.
void voice_update() {
    if (g_demo) return;
    const VoiceSettings s = voice_now();
    const int test = std::max(0, voice_pick(IDC_VO_TEST));
    const bool session = g.ui_running && !g.local_on && g.running_mode == Mode::Network;
    static bool with_session = false;
    const bool want = test || (s.on && session);
    g_voice.set(s);
    g_voice.set_test(test);
    if (g_voice.running() && (!want || with_session != session)) g_voice.stop();
    if (want && !g_voice.running()) {
        with_session = session;
        g_voice.start(session ? &g.engine : nullptr, session ? data_dir_for(fs::path(get_text(g.gamedir))) : fs::path());
    }
}
void voice_end() { g_voice.stop(); }  // before the engine goes

void voice_signs(const VoiceChat::State& st) {  // the lobby
    std::vector<MicSign> now(g_slot_voice.size(), MicSign::None);
    const bool there = g.ui_running && !g.local_on && IsDlgButtonChecked(g.hwnd, IDC_VO_ON) == BST_CHECKED;
    for (size_t i = 0; there && i < now.size(); ++i) {
        const uint64_t id = g_slot_voice[i];
        const auto p = g_voice_percent.find(id);
        if (g_demo) now[i] = i == 3 ? MicSign::Absent : (i == 0 ? g_voice.muted() : p != g_voice_percent.end() && p->second == 0) ? MicSign::Muted : i == 1 ? MicSign::Talks : i == 2 ? MicSign::Muted : MicSign::Quiet;
        else if (static_cast<int>(i) == g_slot_mine) now[i] = g_voice.muted() ? MicSign::Muted : st.me ? MicSign::Talks : MicSign::Quiet;
        else {
            const auto m = st.muted.find(id);
            const auto t = st.talking.find(id);
            now[i] = (p != g_voice_percent.end() && p->second == 0) || (m != st.muted.end() && m->second) ? MicSign::Muted : m == st.muted.end() ? MicSign::Absent
                   : t != st.talking.end() && t->second ? MicSign::Talks : MicSign::Quiet;
        }
    }
    const std::vector<MicSign> was = g_slot_mic;
    g_slot_mic = now;
    for (size_t i = 0; i < std::max(was.size(), now.size()); ++i) {  // only the sign is drawn again
        if (i < was.size() && i < now.size() && was[i] == now[i]) continue;
        RECT ir{};
        if (SendMessageW(g.st_remote, LB_GETITEMRECT, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&ir)) == LB_ERR) continue;
        const RECT r = lobby_mic_rect(ir);
        InvalidateRect(g.st_remote, &r, FALSE);
    }
}
void voice_percent(uint64_t id, int percent) {
    g_voice_percent[id] = percent;
    g_voice.set_volume_of(id, percent);
}
bool voice_row_clicked(size_t row) {  // a click on the sign: mutes, and back again
    if (row >= g_slot_mic.size() || g_slot_mic[row] == MicSign::None || row >= g_slot_voice.size()) return false;
    static std::map<uint64_t, int> before;
    const uint64_t id = g_slot_voice[row];
    if (static_cast<int>(row) == g_slot_mine) g_voice.set_muted(!g_voice.muted());
    else if (const auto p = g_voice_percent.find(id); p != g_voice_percent.end() && p->second == 0) voice_percent(id, before.count(id) ? before[id] : 100);
    else before[id] = p != g_voice_percent.end() ? p->second : 100, voice_percent(id, 0);
    voice_signs(g_voice.state());
    return true;
}

void voice_tick() {
    voice_update();
    const auto st = g_voice.state();
    voice_signs(st);
    if (g.page != kPageVoice) return;
    const auto room = g.ui_running ? g.engine.voice_room() : Engine::VoiceRoom{};
    const VoiceSettings s = voice_now();
    std::wstring say;
    if (!st.problem.empty()) say = widen(st.problem);
    else if (g_voice.test()) {
        say = st.recording ? L"Say something: you should hear yourself. Nobody else does." : L"Opening the microphone...";
        if (st.recording && st.own_ms > 0) say += L" Delay: " + std::to_wstring((st.own_ms + 5) / 10 * 10) + L" thousandths of a second.";
    }
    else if (g_voice.muted() && s.on) say = L"Your microphone is muted (the sign on your place in the lobby).";
    else if (!s.on) say = L"Voice chat is off.";
    else if (g.ui_running && g.local_on) say = L"Not needed in splitscreen.";
    else if (!st.running || room.others.empty()) say = L"Waiting for somebody to talk to.";
    else if (st.me) say = L"They hear you.";
    else if (s.open_mic) say = L"Ready: just talk.";
    else say = std::wstring(L"Ready: hold ") + voice_keys()[static_cast<size_t>(std::max(0, voice_pick(IDC_VO_KEY)))].name + L" to talk, in the game or here.";
    if (say != g_voice_said) g_voice_said = say, SetWindowTextW(GetDlgItem(g.hwnd, IDC_VO_SAYS), say.c_str()), InvalidateRect(GetDlgItem(g.hwnd, IDC_VO_SAYS), nullptr, TRUE);
    for (int i = 0; i < 3; ++i) {
        const bool here = s.on && i < static_cast<int>(room.others.size());
        const HWND who = GetDlgItem(g.hwnd, IDC_VO_WHO + i), vol = GetDlgItem(g.hwnd, IDC_VO_WHO_VOL + i);
        if ((IsWindowVisible(who) != 0) != here) ShowWindow(who, here ? SW_SHOW : SW_HIDE), ShowWindow(vol, here ? SW_SHOW : SW_HIDE);
        g_voice_rows[static_cast<size_t>(i)] = here ? room.others[static_cast<size_t>(i)].id : 0;
        if (!here) continue;
        const auto& o = room.others[static_cast<size_t>(i)];
        const auto t = st.talking.find(o.id);
        const auto pc = g_voice_percent.find(o.id);
        const int percent = pc != g_voice_percent.end() ? pc->second : 100;
        for (size_t k = 0; k < std::size(kVoicePercent); ++k)
            if (kVoicePercent[k] == percent && voice_pick(IDC_VO_WHO_VOL + i) != static_cast<int>(k) && !SendMessageW(vol, CB_GETDROPPEDSTATE, 0, 0)) voice_choose(IDC_VO_WHO_VOL + i, static_cast<int>(k));
        const std::wstring line = widen(o.name) + (t != st.talking.end() && t->second ? L"   (talking)" : L"");
        if (get_text(who) != line) SetWindowTextW(who, line.c_str()), InvalidateRect(who, nullptr, TRUE);
    }
}

bool voice_command(int id, int what) {  // true: it was one of this page's
    if (id == IDC_NAV_VOICE) { show_page(kPageVoice); voice_fill_microphones(); voice_tick(); return true; }
    if (id == IDC_VO_TEST) { if (what == CBN_SELCHANGE) voice_tick(); return true; }
    if (id == IDC_VO_ON || ((id == IDC_VO_MODE || id == IDC_VO_KEY || id == IDC_VO_REACH || id == IDC_VO_VOLUME || id == IDC_VO_MIC || id == IDC_VO_WAY) && what == CBN_SELCHANGE)) { voice_save(); voice_tick(); return true; }
    if (id >= IDC_VO_WHO_VOL && id < IDC_VO_WHO_VOL + 3) {
        const uint64_t who = g_voice_rows[static_cast<size_t>(id - IDC_VO_WHO_VOL)];
        if (what == CBN_SELCHANGE && who) voice_percent(who, kVoicePercent[std::clamp(voice_pick(id), 0, static_cast<int>(std::size(kVoicePercent)) - 1)]);
        return true;
    }
    return false;
}
