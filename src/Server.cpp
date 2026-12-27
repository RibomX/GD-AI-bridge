// Local HTTP server: receives JSON requests, runs them on the game's main thread.
// httplib must come before Geode so winsock2.h wins over winsock.h.
#include <httplib.h>

#include "Api.hpp"
#include "Chat.hpp"
#include "Wifi.hpp"

#include <Geode/Geode.hpp>
#include <atomic>
#include <future>
#include <thread>

using namespace geode::prelude;

namespace {
    httplib::Server* g_server = nullptr;
    int g_port = 0;
    // Set while the server restarts, so long-running requests end and let it stop.
    std::atomic_bool g_restarting = false;

    // Run `fn` on the cocos main thread and wait for its result.
    // Every editor call must go through here: cocos2d is not thread-safe.
    // GD stops its main loop while minimized, so a request can time out; it is
    // then cancelled instead of silently running later when the window returns.
    ApiResult runOnMain(std::function<ApiResult()> fn) {
        auto promise = std::make_shared<std::promise<ApiResult>>();
        auto future = promise->get_future();
        auto cancelled = std::make_shared<std::atomic_bool>(false);
        queueInMainThread([promise, cancelled, fn = std::move(fn)] {
            if (cancelled->exchange(true)) return;
            try {
                promise->set_value(fn());
            } catch (std::exception const& e) {
                promise->set_value(ApiResult::error(500, e.what()));
            }
        });
        if (future.wait_for(std::chrono::seconds(10)) != std::future_status::ready) {
            // If the main thread already picked it up, the result is coming; wait for it.
            if (cancelled->exchange(true)) return future.get();
            return ApiResult::error(504, "Game did not respond in time, nothing was changed. Is the game window minimized?");
        }
        return future.get();
    }

    void send(httplib::Response& res, ApiResult const& result) {
        res.status = result.status;
        res.set_content(result.body.dump(matjson::NO_INDENTATION), "application/json");
    }

    bool isLocal(httplib::Request const& req) {
        return req.remote_addr == "127.0.0.1" || req.remote_addr == "::1" || req.remote_addr == "::ffff:127.0.0.1";
    }

    // Who may use the API. Checked once for every request, before its body is read.
    std::optional<ApiResult> refuse(httplib::Request const& req) {
        // Never web pages: browsers always send Origin on cross-site requests.
        if (req.has_header("Origin")) return ApiResult::error(403, "Requests from browsers are not allowed");

        if (isLocal(req)) {
            // A foreign Host header means DNS rebinding.
            auto host = req.get_header_value("Host");
            auto port = fmt::format(":{}", g_port);
            if (host == "127.0.0.1" + port || host == "localhost" + port) return std::nullopt;
            return ApiResult::error(403, "Requests for foreign hosts are not allowed");
        }

        // From the network: only with Wi-Fi turned on, and only to pair or as a paired PC.
        if (!wifi::enabled()) return ApiResult::error(403, "Wi-Fi connection is turned off");
        if (req.method == "POST" && req.path == "/pair") return std::nullopt;
        auto auth = req.get_header_value("Authorization");
        if (auth.starts_with("Bearer ") && wifi::isPaired(auth.substr(7))) return std::nullopt;
        return ApiResult::error(401, "This PC isn't paired. Pair it with the code shown in the game's AI panel.");
    }

    ApiResult restarting() {
        return ApiResult::error(503, "The connection settings were changed in the game. Try again.");
    }

    using Handler = ApiResult (*)(matjson::Value const& input);

    void route(httplib::Server& server, char const* method, char const* path, Handler handler) {
        auto fn = [handler](httplib::Request const& req, httplib::Response& res) {
            // GET: query params become the input object. POST: JSON body.
            matjson::Value input = matjson::Value::object();
            if (req.method == "GET") {
                for (auto const& [key, value] : req.params) input[key] = value;
            } else if (!req.body.empty()) {
                auto parsed = matjson::parse(req.body);
                if (!parsed) {
                    return send(res, ApiResult::error(400, "Invalid JSON: " + parsed.unwrapErr().message));
                }
                input = std::move(parsed).unwrap();
            }

            send(res, runOnMain([handler, input = std::move(input)] { return handler(input); }));
        };
        if (std::string_view(method) == "GET") server.Get(path, fn);
        else server.Post(path, fn);
    }
}

void startServer(int port) {
    g_port = port;
    g_server = new httplib::Server();
    auto& server = *g_server;

    server.set_pre_routing_handler([](httplib::Request const& req, httplib::Response& res) {
        auto refused = refuse(req);
        if (!refused) return httplib::Server::HandlerResponse::Unhandled;
        send(res, *refused);
        return httplib::Server::HandlerResponse::Handled;
    });

    server.Post("/pair", [](httplib::Request const& req, httplib::Response& res) {
        auto parsed = matjson::parse(req.body);
        if (!parsed) return send(res, ApiResult::error(400, "Send {\"code\": \"123456\"}"));
        send(res, wifi::pair(parsed.unwrap()["code"].asString().unwrapOr("")));
    });

    server.Get("/", [](httplib::Request const& req, httplib::Response& res) {
        send(res, ApiResult::ok(apiInfo()));
    });

    for (auto const& r : apiRoutes()) {
        route(server, r.method, r.path, r.handler);
    }

    // A test runs for many frames: start it, then check on it until it ends.
    server.Post("/test", [](httplib::Request const& req, httplib::Response& res) {
        auto parsed = matjson::parse(req.body.empty() ? "{}" : req.body);
        if (!parsed) return send(res, ApiResult::error(400, "Invalid JSON: " + parsed.unwrapErr().message));
        auto input = std::move(parsed).unwrap();

        auto started = runOnMain([input] { return testStart(input); });
        if (started.status != 200) return send(res, started);

        double timeout = input.contains("timeout") ? input["timeout"].asDouble().unwrapOr(120) : 120;
        while (true) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            if (g_restarting) return send(res, restarting());
            std::optional<ApiResult> done;
            auto polled = runOnMain([&done, timeout] {
                done = testPoll(timeout);
                return ApiResult::ok(nullptr);
            });
            if (polled.status != 200) return send(res, polled);
            if (done) return send(res, *done);
        }
    });

    server.Get("/screenshot", [](httplib::Request const& req, httplib::Response& res) {
        matjson::Value input = matjson::Value::object();
        for (auto const& [key, value] : req.params) input[key] = value;
        bool moved = false;
        auto r = runOnMain([&moved, input] {
            moved = screenshotMove(input);
            return ApiResult::ok(nullptr);
        });
        if (r.status != 200) return send(res, r);
        // Let the editor redraw the ground and background for the new camera position.
        if (moved) std::this_thread::sleep_for(std::chrono::milliseconds(120));
        send(res, runOnMain([input] { return screenshotTake(input); }));
    });

    // Long poll: wait until the user writes in the in-game chat. While a request waits,
    // the panel shows the AI as connected.
    server.Get("/chat/wait", [](httplib::Request const& req, httplib::Response& res) {
        double timeout = 50;
        if (req.has_param("timeout")) timeout = numFromString<double>(req.get_param_value("timeout")).unwrapOr(50);
        timeout = std::clamp(timeout, 0.0, 300.0);

        auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(static_cast<int64_t>(timeout * 1000));
        while (true) {
            std::optional<ApiResult> message;
            auto polled = runOnMain([&message] {
                message = chat::poll();
                return ApiResult::ok(nullptr);
            });
            if (polled.status != 200) return send(res, polled);
            if (message) return send(res, *message);
            if (std::chrono::steady_clock::now() >= deadline) {
                return send(res, ApiResult::ok(matjson::makeObject({
                    {"message", nullptr},
                    {"note", "The user hasn't written anything yet. Call gd_wait_message again to keep listening."},
                })));
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(250));
            if (g_restarting) return send(res, restarting());
        }
    });

    std::thread([port] {
        bool complained = false;
        while (true) {
            g_restarting = false;
            auto host = wifi::enabled() ? "0.0.0.0" : "127.0.0.1";
            log::info("API server listening on {}:{}", host, port);
            if (g_server->listen(host, port)) continue; // stopped by restartServer
            if (!complained) log::error("Could not start API server on port {} (already in use?)", port);
            complained = true;
            std::this_thread::sleep_for(std::chrono::seconds(3));
        }
    }).detach();
}

void restartServer() {
    if (!g_server) return;
    g_restarting = true;
    g_server->stop();
}

std::string lanAddress() {
    // Connecting a UDP socket sends nothing, but picks the network the device would use.
    auto sock = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) return "";
    sockaddr_in remote{};
    remote.sin_family = AF_INET;
    remote.sin_port = htons(9);
    ::inet_pton(AF_INET, "192.0.2.1", &remote.sin_addr);
    sockaddr_in local{};
    socklen_t size = sizeof(local);
    char text[INET_ADDRSTRLEN] = "";
    if (::connect(sock, reinterpret_cast<sockaddr*>(&remote), sizeof(remote)) == 0 &&
        ::getsockname(sock, reinterpret_cast<sockaddr*>(&local), &size) == 0) {
        ::inet_ntop(AF_INET, &local.sin_addr, text, sizeof(text));
    }
    httplib::detail::close_socket(sock);

    // Mobile data gives other addresses, which a PC at home can't reach.
    auto ip = ntohl(local.sin_addr.s_addr);
    bool home = (ip >> 24) == 10 || (ip >> 20) == 0xAC1 || (ip >> 16) == 0xC0A8;
    return home ? text : "";
}
