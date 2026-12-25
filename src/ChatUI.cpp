// The AI button in the editor and the chat panel it opens, styled like GD's own popups.
#include "Chat.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

namespace {
    constexpr float WIDTH = 420.f;
    constexpr float HEIGHT = 290.f;
    constexpr float LIST_WIDTH = 380.f;
    constexpr float LIST_HEIGHT = 150.f;
    constexpr float TEXT_SCALE = .6f;
    constexpr float LIST_TOP = HEIGHT - 55.f;
    constexpr char const* NEWLINE = "\n";

    CCMenuItemSpriteExtra* gdButton(char const* text, char const* bg, float scale, CCObject* target, SEL_MenuHandler cb) {
        auto spr = ButtonSprite::create(text, "goldFont.fnt", bg, .8f);
        spr->setScale(scale);
        return CCMenuItemSpriteExtra::create(spr, target, cb);
    }
}

class ChatPopup : public geode::Popup {
protected:
    ScrollLayer* m_list = nullptr;
    TextInput* m_input = nullptr;
    CCLabelBMFont* m_status = nullptr;
    CCMenuItemSpriteExtra* m_undoBtn = nullptr;
    int m_shownVersion = -1;
    chat::AiState m_shownState{};
    std::string m_shownProgress;
    bool m_shownCanUndo = false;

    CCMenu* m_menu = nullptr;

    bool init() {
        if (!Popup::init(WIDTH, HEIGHT)) return false;
        this->setTitle(chat::isRussian() ? "Чат с ИИ" : "AI Chat");

        // The popup's own menu gets the popup's touch priority; a separate CCMenu would not
        // receive clicks. Put it at 0,0 so button positions are popup coordinates.
        m_menu = m_buttonMenu;
        m_menu->ignoreAnchorPointForPosition(false);
        m_menu->setAnchorPoint({0, 0});
        m_menu->setPosition({0, 0});

        auto center = CCPoint(WIDTH / 2, HEIGHT / 2);

        m_status = CCLabelBMFont::create("", "bigFont.fnt");
        m_status->setScale(.35f);
        m_status->setPosition({center.x, HEIGHT - 44.f});
        m_mainLayer->addChild(m_status);

        // Brown list like GD's level comments: rows in two alternating shades.
        auto listBg = CCLayerColor::create({191, 114, 62, 255}, LIST_WIDTH, LIST_HEIGHT);
        listBg->setPosition({center.x - LIST_WIDTH / 2, LIST_TOP - LIST_HEIGHT});
        m_mainLayer->addChild(listBg);

        m_list = ScrollLayer::create({LIST_WIDTH, LIST_HEIGHT});
        m_list->setAnchorPoint({0, 0});
        m_list->setPosition({center.x - LIST_WIDTH / 2, LIST_TOP - LIST_HEIGHT});
        m_mainLayer->addChild(m_list);

        m_input = TextInput::create(300.f, chat::isRussian() ? "Напишите ИИ..." : "Write to the AI...", "chatFont.fnt");
        m_input->setCommonFilter(CommonFilter::Text);
        m_input->setMaxCharCount(500);
        m_input->setAnchorPoint({.5f, .5f});
        m_input->setPosition({center.x - 40.f, 55.f});
        m_input->setEnterCallback([this](std::string const&) { this->sendInput(); });
        m_mainLayer->addChild(m_input);

        auto send = gdButton(chat::isRussian() ? "Отправить" : "Send", "GJ_button_01.png", .8f, this, menu_selector(ChatPopup::onSend));
        send->setPosition({center.x + 155.f, 55.f});
        m_menu->addChild(send);

        m_undoBtn = gdButton(chat::isRussian() ? "Отменить действия ИИ" : "Undo AI changes", "GJ_button_02.png", .7f, this, menu_selector(ChatPopup::onUndoAll));
        m_undoBtn->setPosition({center.x - 50.f, 22.f});
        m_menu->addChild(m_undoBtn);

        auto clear = gdButton(chat::isRussian() ? "Очистить" : "Clear", "GJ_button_04.png", .7f, this, menu_selector(ChatPopup::onClear));
        clear->setPosition({center.x + 105.f, 22.f});
        m_menu->addChild(clear);

        this->refresh();
        this->schedule(schedule_selector(ChatPopup::tick), .25f);
        return true;
    }

    void tick(float) { this->refresh(); }

    void refresh() {
        auto state = chat::aiState();
        bool canUndo = chat::canUndoAll();
        if (state != m_shownState || chat::progress() != m_shownProgress || m_shownVersion == -1) {
            switch (state) {
                case chat::AiState::Working:
                    m_status->setString(chat::isRussian()
                        ? (chat::progress().empty() ? "ИИ работает..." : ("ИИ работает: " + chat::progress()).c_str())
                        : (chat::progress().empty() ? "AI is working..." : ("AI is working: " + chat::progress()).c_str()));
                    m_status->setColor({255, 230, 90});
                    break;
                case chat::AiState::Connected:
                    m_status->setString(chat::isRussian() ? "ИИ подключён" : "AI connected");
                    m_status->setColor({120, 255, 120});
                    break;
                default:
                    m_status->setString(chat::isRussian()
                        ? "ИИ не подключён — попросите приложение ИИ подключиться к чату Geometry Dash"
                        : "AI not connected - ask your AI app to listen to the GD chat");
                    m_status->setColor({255, 120, 120});
            }
            m_status->limitLabelWidth(LIST_WIDTH, .35f, .2f);
        }
        // Always clickable; when there's nothing to undo it says so instead of silently ignoring the click.
        m_undoBtn->setOpacity(canUndo ? 255 : 150);
        m_shownState = state;
        m_shownProgress = chat::progress();
        m_shownCanUndo = canUndo;

        if (chat::version() == m_shownVersion) return;
        m_shownVersion = chat::version();
        this->rebuildList();
    }

    // Wrap text into lines that fit `width` at TEXT_SCALE (chatFont, like GD comments).
    static std::string wrap(std::string const& text, float width) {
        auto measure = CCLabelBMFont::create("", "chatFont.fnt");
        auto fits = [&](std::string const& line) {
            measure->setString(line.c_str());
            return measure->getContentSize().width * TEXT_SCALE <= width;
        };
        std::string out;
        for (auto const& paragraph : string::split(text, NEWLINE)) {
            std::string line;
            for (auto const& word : string::split(paragraph, " ")) {
                auto candidate = line.empty() ? word : line + " " + word;
                if (line.empty() || fits(candidate)) {
                    line = candidate;
                } else {
                    out += line + NEWLINE;
                    line = word;
                }
            }
            out += line + NEWLINE;
        }
        if (!out.empty()) out.pop_back();
        return out;
    }

    // The player's own icon and colors, or a green robot-ish cube for the AI.
    static CCNode* icon(bool user) {
        auto gm = GameManager::get();
        auto player = SimplePlayer::create(user ? gm->getPlayerFrame() : 1);
        if (user) {
            player->setColor(gm->colorForIdx(gm->getPlayerColor()));
            player->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));
        } else {
            player->setColor({90, 255, 120});
            player->setSecondColor({0, 200, 255});
        }
        player->setScale(.6f);
        return player;
    }

    // One row, like a level comment: icon, name in gold, text below in white.
    CCNode* row(chat::Message const& m, float width, bool dark) {
        constexpr float PAD = 6.f, ICON = 26.f;
        bool info = m.kind == chat::Kind::Info;
        bool user = m.kind == chat::Kind::User;
        float textX = info ? PAD : PAD + ICON + 4.f;

        auto text = CCLabelBMFont::create(wrap(m.text, width - textX - PAD).c_str(), "chatFont.fnt");
        text->setScale(TEXT_SCALE);
        text->setAnchorPoint({0, 1});
        float textHeight = text->getScaledContentSize().height;

        CCLabelBMFont* name = nullptr;
        float nameHeight = 0;
        if (!info) {
            auto gm = GameManager::get();
            auto playerName = gm->m_playerName.empty() ? (chat::isRussian() ? std::string("Вы") : std::string("You")) : std::string(gm->m_playerName);
            name = CCLabelBMFont::create(user ? playerName.c_str() : "AI", "goldFont.fnt");
            name->setScale(.5f);
            name->setAnchorPoint({0, 1});
            if (!user) name->setColor({140, 255, 140});
            nameHeight = name->getScaledContentSize().height;
        }

        float height = std::max(info ? 0.f : ICON, nameHeight + textHeight) + 2 * PAD;
        auto bg = CCLayerColor::create(dark ? ccColor4B{161, 88, 44, 255} : ccColor4B{194, 114, 62, 255}, width, height);

        if (info) {
            text->setColor({255, 230, 190});
            text->setAnchorPoint({.5f, 1});
            text->setAlignment(kCCTextAlignmentCenter);
            text->setPosition({width / 2, height - PAD});
        } else {
            auto ic = icon(user);
            ic->setPosition({PAD + ICON / 2, height - PAD - ICON / 2});
            bg->addChild(ic);
            name->setPosition({textX, height - PAD + 2.f});
            bg->addChild(name);
            text->setPosition({textX, height - PAD - nameHeight});
        }
        bg->addChild(text);
        return bg;
    }

    void rebuildList() {
        auto content = m_list->m_contentLayer;
        content->removeAllChildren();

        float width = m_list->getContentSize().width;
        std::vector<CCNode*> rows;
        auto const& history = chat::history();
        if (history.empty()) {
            rows.push_back(this->row({chat::Kind::Info,
                (chat::isRussian()
                    ? "Напишите, что нужно построить или изменить на уровне. ИИ, подключённый через MCP, прочитает сообщение и внесёт изменения прямо в редакторе."
                    : "Write what you want to build or change in this level. "
                      "The AI connected through MCP reads it and edits the level live.")}, width, true));
        }
        for (size_t i = 0; i < history.size(); i++) rows.push_back(this->row(history[i], width, i % 2 == 0));

        float total = 0;
        for (auto r : rows) total += r->getContentSize().height;
        float height = std::max(total, m_list->getContentSize().height);
        content->setContentSize({width, height});

        float y = height;
        for (auto r : rows) {
            y -= r->getContentSize().height;
            r->setPosition({0, y});
            content->addChild(r);
        }
        // Newest message at the bottom, in view.
        content->setPositionY(0);
    }

    void sendInput() {
        auto text = std::string(m_input->getString());
        if (text.find_first_not_of(" \t") == std::string::npos) return;
        chat::send(text);
        m_input->setString("");
        this->refresh();
    }

    void onSend(CCObject*) { this->sendInput(); }
    void onUndoAll(CCObject*) {
        if (!chat::canUndoAll()) {
            Notification::create(chat::isRussian()
                ? "Нечего отменять: ИИ ещё ничего не изменил после вашего последнего сообщения"
                : "Nothing to undo: the AI hasn't changed anything since your last message", NotificationIcon::Info)->show();
            return;
        }
        if (auto lel = LevelEditorLayer::get()) chat::undoAll(lel);
        this->refresh();
    }
    void onClear(CCObject*) {
        createQuickPopup(chat::isRussian() ? "Очистить чат" : "Clear chat",
            chat::isRussian() ? "Удалить историю чата этого уровня?" : "Delete the chat history of this level?",
            chat::isRussian() ? "Отмена" : "Cancel", chat::isRussian() ? "Очистить" : "Clear", [this](auto, bool clear) {
            if (clear) chat::clearHistory();
        });
    }

public:
    static ChatPopup* create() {
        auto ret = new ChatPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(AIEditorUI, EditorUI) {
    struct Fields {
        int seenVersion = -1;
        size_t seenMessages = 0;
    };

    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;

        auto winSize = CCDirector::get()->getWinSize();
        // One plain square GD button with the label on top (ButtonSprite stretches badly this small).
        auto spr = CCSprite::create("GJ_button_01.png");
        auto label = CCLabelBMFont::create("AI", "bigFont.fnt");
        label->setScale(.55f);
        label->setPosition(spr->getContentSize() / 2 + CCPoint(0, 1.f));
        spr->addChild(label);
        spr->setScale(.75f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AIEditorUI::onAIChat));
        btn->setID("ai-chat-button"_spr);
        auto menu = CCMenu::create();
        menu->setID("ai-chat-menu"_spr);
        menu->addChild(btn);
        menu->setPosition({winSize.width / 2 - 125.f, winSize.height - 18.f});
        this->addChild(menu, 10);

        m_fields->seenMessages = chat::history().size();
        this->schedule(schedule_selector(AIEditorUI::checkReplies), .5f);
        return true;
    }

    void onAIChat(CCObject*) {
        if (auto popup = ChatPopup::create()) popup->show();
    }

    // When the chat panel is closed, show a small notification for new AI answers.
    void checkReplies(float) {
        auto const& history = chat::history();
        if (history.size() < m_fields->seenMessages) m_fields->seenMessages = history.size();
        bool panelOpen = CCScene::get() && CCScene::get()->getChildByType<ChatPopup>(0);
        for (size_t i = m_fields->seenMessages; i < history.size(); i++) {
            if (history[i].kind != chat::Kind::Ai || panelOpen) continue;
            auto text = history[i].text;
            if (text.size() > 60) text = text.substr(0, 57) + "...";
            Notification::create("AI: " + text, NotificationIcon::Info)->show();
        }
        m_fields->seenMessages = history.size();
    }
};
