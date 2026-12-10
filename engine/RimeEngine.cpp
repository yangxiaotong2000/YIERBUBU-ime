#include "RimeEngine.h"

#ifndef RIME_IMPORTS
#define RIME_IMPORTS
#endif
#include <rime_api.h>

#include <windows.h>

#include <cwctype>
#include <mutex>
#include <string>

namespace {

std::mutex g_rime_mu;
bool g_rime_inited = false;
int g_rime_users = 0;

std::wstring Utf8ToWide(const char* utf8) {
    if (!utf8 || !*utf8) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, nullptr, 0);
    if (n <= 1) return {};
    std::wstring out(static_cast<size_t>(n - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, out.data(), n);
    return out;
}

constexpr int kXK_BackSpace = 0xff08;
constexpr int kXK_Return = 0xff0d;
constexpr int kXK_Escape = 0xff1b;
constexpr int kXK_Home = 0xff50;
constexpr int kXK_Left = 0xff51;
constexpr int kXK_Up = 0xff52;
constexpr int kXK_Right = 0xff53;
constexpr int kXK_Down = 0xff54;
constexpr int kXK_Prior = 0xff55; // Page_Up
constexpr int kXK_Next = 0xff56;  // Page_Down
constexpr int kXK_End = 0xff57;
constexpr int kXK_Delete = 0xffff;
constexpr int kXK_space = 0x0020;

RimeApi* Api() { return rime_get_api(); }

} // namespace

RimeEngine::RimeEngine() = default;

RimeEngine::~RimeEngine() {
    Shutdown();
}

bool RimeEngine::Init(const std::string& shared_dir, const std::string& user_dir) {
    std::lock_guard<std::mutex> lock(g_rime_mu);
    auto* api = Api();
    if (!api) return false;

    if (!g_rime_inited) {
        RIME_STRUCT(RimeTraits, traits);
        traits.shared_data_dir = shared_dir.c_str();
        traits.user_data_dir = user_dir.c_str();
        traits.distribution_name = "YIERBUBU";
        traits.distribution_code_name = "yierbubu_ime";
        traits.distribution_version = "0.3.0";
        traits.app_name = "rime.yierbubu_ime";
        traits.min_log_level = 2;
        traits.log_dir = "";

        api->setup(&traits);
        api->initialize(nullptr);
        if (api->start_maintenance(True)) {
            api->join_maintenance_thread();
        }
        g_rime_inited = true;
    }

    session_ = api->create_session();
    if (!session_) return false;
    api->select_schema(session_, "yierbubu");
    // Chinese punctuation by default (，。 not ,.)
    api->set_option(session_, "ascii_punct", False);
    api->set_option(session_, "full_shape", False);
    ++g_rime_users;
    ready_ = true;
    SyncState();
    return true;
}

void RimeEngine::Shutdown() {
    std::lock_guard<std::mutex> lock(g_rime_mu);
    auto* api = Api();
    if (session_ && api) {
        api->destroy_session(session_);
        session_ = 0;
        if (g_rime_users > 0) --g_rime_users;
    }
    ready_ = false;
    preedit_.clear();
    candidates_.clear();
    last_commit_.clear();
    highlighted_ = 0;

    if (g_rime_inited && g_rime_users == 0 && api) {
        api->finalize();
        g_rime_inited = false;
    }
}

void RimeEngine::Clear() {
    if (!ready_) return;
    Api()->clear_composition(session_);
    last_commit_.clear();
    SyncState();
}

bool RimeEngine::ProcessKey(int keycode, int mask) {
    if (!ready_) return false;
    const Bool handled = Api()->process_key(session_, keycode, mask);
    SyncState();
    return handled == True;
}

bool RimeEngine::PushLetter(wchar_t ch) {
    ch = static_cast<wchar_t>(towlower(ch));
    if (ch < L'a' || ch > L'z') return false;
    return ProcessKey(static_cast<int>(ch));
}

bool RimeEngine::PushKey(int keycode, int mask) {
    return ProcessKey(keycode, mask);
}

bool RimeEngine::Backspace() {
    return ProcessKey(kXK_BackSpace);
}

bool RimeEngine::Select(size_t index) {
    if (!ready_) return false;
    last_commit_.clear();
    auto* api = Api();
    Bool ok = False;
    if (RIME_API_AVAILABLE(api, select_candidate_on_current_page)) {
        ok = api->select_candidate_on_current_page(session_, index);
    } else {
        ok = api->process_key(session_, static_cast<int>('1' + index), 0);
    }
    SyncState();
    return ok == True || !last_commit_.empty();
}

bool RimeEngine::ConfirmFirst() {
    if (!ready_) return false;
    last_commit_.clear();
    ProcessKey(kXK_space);
    return !last_commit_.empty() || !composing();
}

bool RimeEngine::ConfirmRaw() {
    if (!ready_) return false;
    last_commit_.clear();
    ProcessKey(kXK_Return);
    return !last_commit_.empty();
}

bool RimeEngine::Escape() {
    ProcessKey(kXK_Escape);
    Clear();
    return true;
}

bool RimeEngine::MoveCaret(int delta) {
    if (delta < 0) return ProcessKey(kXK_Left);
    if (delta > 0) return ProcessKey(kXK_Right);
    return false;
}

bool RimeEngine::MoveCandidate(int delta) {
    if (delta < 0) return ProcessKey(kXK_Up);
    if (delta > 0) return ProcessKey(kXK_Down);
    return false;
}

bool RimeEngine::ChangePage(int delta) {
    if (delta < 0) return ProcessKey(kXK_Prior);
    if (delta > 0) return ProcessKey(kXK_Next);
    return false;
}

bool RimeEngine::CaretHome() { return ProcessKey(kXK_Home); }
bool RimeEngine::CaretEnd() { return ProcessKey(kXK_End); }
bool RimeEngine::DeleteForward() { return ProcessKey(kXK_Delete); }

bool RimeEngine::SetAsciiMode(bool ascii) {
    if (!ready_) return false;
    Api()->set_option(session_, "ascii_mode", ascii ? True : False);
    SyncState();
    return true;
}

bool RimeEngine::SetAsciiPunct(bool ascii) {
    if (!ready_) return false;
    Api()->set_option(session_, "ascii_punct", ascii ? True : False);
    SyncState();
    return true;
}

void RimeEngine::SyncState() {
    preedit_.clear();
    candidates_.clear();
    highlighted_ = 0;
    has_prev_page_ = false;
    has_next_page_ = false;
    if (!ready_) return;
    auto* api = Api();

    RIME_STRUCT(RimeCommit, commit);
    if (api->get_commit(session_, &commit)) {
        if (commit.text) last_commit_ = Utf8ToWide(commit.text);
        api->free_commit(&commit);
    }

    RIME_STRUCT(RimeContext, context);
    if (!api->get_context(session_, &context)) return;

    if (context.composition.preedit) {
        preedit_ = Utf8ToWide(context.composition.preedit);
    }
    if (context.menu.candidates && context.menu.num_candidates > 0) {
        candidates_.reserve(static_cast<size_t>(context.menu.num_candidates));
        for (int i = 0; i < context.menu.num_candidates; ++i) {
            const char* text = context.menu.candidates[i].text;
            candidates_.push_back(Utf8ToWide(text ? text : ""));
        }
        if (context.menu.highlighted_candidate_index >= 0) {
            highlighted_ = static_cast<size_t>(context.menu.highlighted_candidate_index);
        }
        has_prev_page_ = context.menu.page_no > 0;
        has_next_page_ = context.menu.is_last_page == False;
    } else if (RIME_API_AVAILABLE(api, candidate_list_begin)) {
        // Fallback iterator API (some builds leave menu.candidates empty).
        RimeCandidateListIterator it{};
        if (api->candidate_list_begin(session_, &it)) {
            while (api->candidate_list_next(&it)) {
                candidates_.push_back(Utf8ToWide(it.candidate.text ? it.candidate.text : ""));
                if (candidates_.size() >= 9) break;
            }
            api->candidate_list_end(&it);
        }
    }
    api->free_context(&context);
}
