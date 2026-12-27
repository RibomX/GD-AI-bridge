#include "Wifi.hpp"

#include <Geode/Geode.hpp>
#include <atomic>
#include <chrono>
#include <mutex>
#include <random>

using namespace geode::prelude;

namespace {
    using Clock = std::chrono::steady_clock;

    constexpr auto CODE_LIFETIME = std::chrono::minutes(5);
    constexpr auto LOCKOUT = std::chrono::seconds(60);
    constexpr int MAX_WRONG = 5;
    constexpr size_t MAX_PAIRED = 5;

    std::atomic_bool g_enabled = false;

    std::mutex g_mutex; // guards everything below
    std::vector<std::string> g_tokens;
    std::string g_code;
    Clock::time_point g_codeMade{};
    int g_wrong = 0;
    Clock::time_point g_lockedUntil{};

    std::string randomDigits(size_t count) {
        std::random_device rng;
        std::uniform_int_distribution<int> digit(0, 9);
        std::string s;
        while (s.size() < count) s += static_cast<char>('0' + digit(rng));
        return s;
    }

    std::string randomToken() {
        std::random_device rng;
        std::string s;
        for (int i = 0; i < 8; i++) s += fmt::format("{:08x}", static_cast<uint32_t>(rng()));
        return s;
    }

    void saveTokens(std::vector<std::string> const& tokens) {
        auto list = matjson::Value::array();
        for (auto const& t : tokens) list.push(t);
        Mod::get()->setSavedValue("paired-pcs", list);
    }
}

namespace wifi {
    void load() {
        g_enabled = Mod::get()->getSettingValue<bool>("wifi");
        std::lock_guard lock(g_mutex);
        for (auto const& t : Mod::get()->getSavedValue<matjson::Value>("paired-pcs")) {
            if (auto token = t.asString().unwrapOr(""); !token.empty()) g_tokens.push_back(token);
        }
    }

    bool enabled() { return g_enabled; }

    void setEnabled(bool on) {
        if (g_enabled.exchange(on) == on) return;
        restartServer();
    }

    std::string code() {
        std::lock_guard lock(g_mutex);
        if (g_code.empty() || Clock::now() - g_codeMade > CODE_LIFETIME) {
            g_code = randomDigits(6);
            g_codeMade = Clock::now();
        }
        return g_code;
    }

    ApiResult pair(std::string const& code) {
        std::vector<std::string> tokens;
        std::string token;
        {
            std::lock_guard lock(g_mutex);
            auto now = Clock::now();
            if (now < g_lockedUntil) return ApiResult::error(429, "Too many wrong codes. Wait a minute, then use the new code shown in the game.");
            if (g_code.empty() || now - g_codeMade > CODE_LIFETIME) {
                return ApiResult::error(403, "The code has expired. Open the AI panel in the game's editor to see the current one.");
            }
            if (code != g_code) {
                if (++g_wrong >= MAX_WRONG) {
                    g_wrong = 0;
                    g_code.clear();
                    g_lockedUntil = now + LOCKOUT;
                }
                return ApiResult::error(403, "Wrong code. Ask the user to check the code shown in the game's AI panel.");
            }
            g_wrong = 0;
            g_code.clear(); // each code pairs one PC
            token = randomToken();
            g_tokens.push_back(token);
            if (g_tokens.size() > MAX_PAIRED) g_tokens.erase(g_tokens.begin());
            tokens = g_tokens;
        }
        queueInMainThread([tokens] { saveTokens(tokens); });
        return ApiResult::ok(matjson::makeObject({{"token", token}}));
    }

    bool isPaired(std::string const& token) {
        std::lock_guard lock(g_mutex);
        return !token.empty() && std::ranges::find(g_tokens, token) != g_tokens.end();
    }

    bool hasPaired() {
        std::lock_guard lock(g_mutex);
        return !g_tokens.empty();
    }

    void forgetAll() {
        {
            std::lock_guard lock(g_mutex);
            g_tokens.clear();
            g_code.clear();
        }
        saveTokens({});
    }
}
