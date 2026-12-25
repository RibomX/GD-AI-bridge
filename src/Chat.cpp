#include "Chat.hpp"

#include <Geode/Geode.hpp>
#include <chrono>
#include <deque>
#include <map>

using namespace geode::prelude;

namespace {
    using Clock = std::chrono::steady_clock;

    constexpr size_t MAX_SAVED = 60;

    std::map<std::string, std::vector<chat::Message>> g_histories;
    bool g_loaded = false;
    std::deque<std::string> g_pending;
    bool g_working = false;
    std::string g_progress;
    int g_version = 0;
    Clock::time_point g_lastSeen{};

    // Undo position when the AI picked up the last message, per editor session.
    LevelEditorLayer* g_undoLayer = nullptr;
    int g_undoSteps = 0;

    std::string levelKey() {
        auto lel = LevelEditorLayer::get();
        return lel && lel->m_level ? std::string(lel->m_level->m_levelName) : "";
    }

    char const* kindName(chat::Kind k) {
        return k == chat::Kind::User ? "user" : k == chat::Kind::Ai ? "ai" : "info";
    }

    void load() {
        if (g_loaded) return;
        g_loaded = true;
        auto saved = Mod::get()->getSavedValue<matjson::Value>("chat-history");
        if (!saved.isObject()) return;
        for (auto const& list : saved) {
            auto& history = g_histories[list.getKey().value_or("")];
            for (auto const& m : list) {
                auto kind = m["kind"].asString().unwrapOr("info");
                history.push_back({
                    kind == "user" ? chat::Kind::User : kind == "ai" ? chat::Kind::Ai : chat::Kind::Info,
                    m["text"].asString().unwrapOr(""),
                });
            }
        }
    }

    void save() {
        auto all = matjson::Value::object();
        for (auto const& [level, history] : g_histories) {
            auto list = matjson::Value::array();
            auto start = history.size() > MAX_SAVED ? history.size() - MAX_SAVED : 0;
            for (size_t i = start; i < history.size(); i++) {
                list.push(matjson::makeObject({{"kind", kindName(history[i].kind)}, {"text", history[i].text}}));
            }
            all[level] = list;
        }
        Mod::get()->setSavedValue("chat-history", all);
    }

    std::vector<chat::Message>& current() {
        load();
        return g_histories[levelKey()];
    }

    void add(chat::Kind kind, std::string text) {
        current().push_back({kind, std::move(text)});
        save();
        g_version++;
    }

}

namespace chat {
    std::vector<Message> const& history() { return current(); }

    void send(std::string text) {
        if (text.empty()) return;
        add(Kind::User, text);
        g_pending.push_back(std::move(text));
    }

    void clearHistory() {
        current().clear();
        save();
        g_version++;
    }

    int undoAll(LevelEditorLayer* lel) {
        if (!canUndoAll()) return 0;
        int undone = 0;
        for (; undone < g_undoSteps; undone++) lel->m_editorUI->undoLastAction(nullptr);
        g_undoSteps = 0;
        add(Kind::Info, isRussian()
            ? fmt::format("Отменено изменений ИИ: {}.", undone)
            : fmt::format("Undid {} AI change{}.", undone, undone == 1 ? "" : "s"));
        return undone;
    }

    bool canUndoAll() {
        auto lel = LevelEditorLayer::get();
        return lel && lel == g_undoLayer && g_undoSteps > 0;
    }

    bool isRussian() {
        return Mod::get()->getSettingValue<std::string>("language") != "English";
    }

    AiState aiState() {
        if (g_working) return AiState::Working;
        return Clock::now() - g_lastSeen < std::chrono::seconds(10) ? AiState::Connected : AiState::Disconnected;
    }

    std::string const& progress() { return g_progress; }

    int version() { return g_version; }

    std::optional<ApiResult> poll() {
        auto wasConnected = aiState() != AiState::Disconnected;
        g_lastSeen = Clock::now();
        if (!wasConnected) g_version++;
        if (g_pending.empty()) return std::nullopt;

        std::string message;
        for (auto const& m : g_pending) message += (message.empty() ? "" : "\n") + m;
        auto delivered = g_pending.size();
        g_pending.clear();
        g_working = true;
        g_progress.clear();
        g_version++;

        auto lel = LevelEditorLayer::get();
        g_undoLayer = lel;
        g_undoSteps = 0;

        // A few earlier messages, so the AI keeps the thread after reconnecting.
        auto const& h = current();
        auto earlier = matjson::Value::array();
        size_t end = h.size(), count = 0;
        while (end > 0 && count < delivered && h[end - 1].kind == Kind::User) end--, count++;
        for (size_t i = end > 8 ? end - 8 : 0; i < end; i++) {
            earlier.push(matjson::makeObject({{"from", kindName(h[i].kind)}, {"text", h[i].text}}));
        }
        return ApiResult::ok(matjson::makeObject({
            {"message", message},
            {"level_name", levelKey()},
            {"in_editor", lel != nullptr},
            {"earlier", earlier},
        }));
    }

    ApiResult reply(matjson::Value const& input) {
        auto text = input["text"].asString().unwrapOr("");
        if (text.empty()) return ApiResult::error(400, "Send {\"text\": \"...\", \"final\"?: true}");
        g_lastSeen = Clock::now();
        bool final = input["final"].asBool().unwrapOr(true);
        if (final) {
            g_working = false;
            g_progress.clear();
            add(Kind::Ai, text);
        } else {
            g_working = true;
            g_progress = text;
            g_version++;
        }
        return ApiResult::ok(matjson::makeObject({{"ok", true}}));
    }

    void countUndoSteps(int steps) {
        if (LevelEditorLayer::get() != g_undoLayer) return;
        g_undoSteps = std::max(0, g_undoSteps + steps);
    }
}
