#pragma once
// In-editor AI chat. The user writes in a panel in the editor; an AI connected through
// MCP picks the messages up (/chat/wait) and answers (/chat/reply). Main thread only.

#include "Api.hpp"

#include <string>
#include <vector>

class LevelEditorLayer;

namespace chat {
    enum class Kind { User, Ai, Info };

    struct Message {
        Kind kind;
        std::string text;
    };

    enum class AiState { Disconnected, Connected, Working };

    // Panel side
    // Conversation of the level open in the editor.
    std::vector<Message> const& history();
    void send(std::string text);
    void clearHistory();
    // Undo every editor change made since the AI picked up the last message.
    int undoAll(LevelEditorLayer* lel);
    bool canUndoAll();
    AiState aiState();
    // Selected UI language (Russian by default; English is available in mod settings).
    bool isRussian();
    std::string const& progress();
    // Bumped on every change, so the panel knows when to redraw.
    int version();

    // AI side
    // Next message for the AI, or nothing if the user hasn't written anything yet.
    std::optional<ApiResult> poll();
    ApiResult reply(matjson::Value const& input);
    // Every editor change the API makes reports its undo steps, so "Undo AI changes" knows how many to undo.
    void countUndoSteps(int steps);
}
