#pragma once
// Lets an AI on a PC reach the game on a phone over the home Wi-Fi. Off by default.
// A PC pairs once with the code shown in the AI panel and gets a token for all later requests.
// Safe to call from any thread, except setEnabled, code and forgetAll (main thread).

#include "Api.hpp"

#include <string>

namespace wifi {
    void load();
    bool enabled();
    void setEnabled(bool on);

    // The code to show in the panel. Pairing only works while it is, or recently was, on screen.
    std::string code();
    ApiResult pair(std::string const& code);
    bool isPaired(std::string const& token);
    bool hasPaired();
    void forgetAll();
}

// Server.cpp: this device's address on the Wi-Fi ("192.168.1.23"), empty if there is none.
std::string lanAddress();
// Applies wifi::enabled(): listen on the network, or only on this device.
void restartServer();
