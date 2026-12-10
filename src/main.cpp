#include <Geode/Geode.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <random>
#include <vector>
#include <string>
#include <ctime>
#include <algorithm>
#include <cctype>

using namespace geode::prelude;

struct DemonCard {
    int id;
    int aredlRank;
    std::string name;
    std::string creator;
};

struct RarityStyle {
    std::string name;
    ccColor3B color;
};

struct PulledCard {
    DemonCard card;
    std::string finish; // "Normal", "Foil", "Holo"
    bool isNew;
};

class GachaDB {
public:
    // Exact AREDL Rank -> Rarity Tier mapping
    static RarityStyle getRarityForRank(int rank) {
        if (rank == 1)                    return {"God",       {255, 65, 95}};   // #1 Divine Crimson
        if (rank >= 2 && rank <= 10)      return {"Mythic",    {255, 215, 0}};   // #2-10 Gold
        if (rank >= 11 && rank <= 25)     return {"Legendary", {255, 135, 30}};  // #11-25 Orange
        if (rank >= 26 && rank <= 50)     return {"Epic",      {200, 80, 255}};  // #26-50 Purple
        if (rank >= 51 && rank <= 250)    return {"Rare",      {70, 170, 255}};  // #51-250 Blue
        if (rank >= 251 && rank <= 750)   return {"Uncommon",  {75, 225, 195}};  // #251-750 Teal
        return                                   {"Common",    {110, 235, 110}}; // #751+ Green
    }

    static const std::vector<DemonCard>& getPool() {
        static const std::vector<DemonCard> pool = {
            // #1 God
            {1, 1, "Grief", "Icedcave"},
            // #2-10 Mythic
            {2, 2, "Artemis 13", "Mvngo"},
            {3, 3, "Tidal Wave", "OniLink"},
            {4, 4, "Acheron", "ryamu"},
            {5, 5, "Avernus", "PockeWindfish"},
            {6, 6, "Silent clubstep", "TheRealSailent"},
            {7, 7, "Anathema", "nikroplays"},
            {8, 8, "Slaughterhouse", "Icedcave"},
            {9, 9, "Abyss of Darkness", "Exen"},
            {10, 10, "Tunnel of Despair", "Exen"},
            // #11-25 Legendary
            {11, 12, "Kocmoc", "cherryteam"},
            {12, 13, "Sakupen Circles", "Nick24"},
            {13, 15, "Firework", "Trick"},
            {14, 17, "Limbo", "MindCap"},
            {15, 19, "Kyouki", "Demishio"},
            {16, 22, "Tartarus", "Dolphy"},
            {17, 25, "The Hallucination", "SyQual"},
            // #26-50 Epic
            {18, 28, "Solar Flare", "Linear"},
            {19, 32, "Edge of Destiny", "CDMusic"},
            {20, 35, "Zodiac", "Xander556"},
            {21, 41, "Hard Machine", "Komp"},
            {22, 48, "Oblivion", "dice88"},
            // #51-250 Rare
            {23, 55, "Bloodlust", "Knobbelboy"},
            {24, 72, "Crimson Planet", "TrueOmega"},
            {25, 110, "Yatagarasu", "TrusTa"},
            {26, 140, "Sonic Wave", "Cyclic"},
            {27, 210, "Bloodbath", "Riot"},
            // #251-750 Uncommon
            {28, 310, "Artificial Ascent", "ViPriN"},
            {29, 420, "Black Blizzard", "KrmaL"},
            {30, 540, "Blade of Justice", "Manix648"},
            {31, 680, "Cataclysm", "Ggb0y"},
            // #751+ Common
            {32, 790, "Allegiance", "nikroplays"},
            {33, 840, "Hypersonic", "ViPriN"},
            {34, 890, "Acu", "Neigefeu"},
            {35, 950, "Thanatophobia", "ARTU"},
            {36, 1020, "Troll Level", "Lexycat"}
        };
        return pool;
    }

    static const DemonCard* findCardById(int id) {
        for (const auto& c : getPool()) {
            if (c.id == id) return &c;
        }
        return nullptr;
    }

    static int getPacksAvailable() {
        int packs = Mod::get()->getSavedValue<int>("packs_available", 3);
        int64_t lastRecharge = Mod::get()->getSavedValue<int64_t>("last_recharge_ts", 0);
        int64_t now = static_cast<int64_t>(std::time(nullptr));

        if (lastRecharge == 0) {
            Mod::get()->setSavedValue("last_recharge_ts", now);
            return packs;
        }

        if (packs < 5 && now > lastRecharge) {
            int earned = static_cast<int>((now - lastRecharge) / 600);
            if (earned > 0) {
                packs = std::min(5, packs + earned);
                Mod::get()->setSavedValue("packs_available", packs);
                Mod::get()->setSavedValue("last_recharge_ts", now);
            }
        }
        return packs;
    }

    static int getSecondsUntilNextPack() {
        if (getPacksAvailable() >= 5) return 0;
        int64_t lastRecharge = Mod::get()->getSavedValue<int64_t>("last_recharge_ts", static_cast<int64_t>(std::time(nullptr)));
        int64_t now = static_cast<int64_t>(std::time(nullptr));
        return std::max(0, 600 - static_cast<int>(now - lastRecharge));
    }

    static void addPacks(int amount) {
        Mod::get()->setSavedValue("packs_available", getPacksAvailable() + amount);
    }

    static std::string saveKey(int cardId, const std::string& finish) {
        return fmt::format("card_{}_{}", cardId, finish);
    }

    static int getOwnedCount(int cardId, const std::string& finish) {
        return Mod::get()->getSavedValue<int>(saveKey(cardId, finish), 0);
    }

    static void modifyOwnedCount(int cardId, const std::string& finish, int delta) {
        int next = std::max(0, getOwnedCount(cardId, finish) + delta);
        Mod::get()->setSavedValue(saveKey(cardId, finish), next);
    }

    static int getTotalOwnedForDemon(int cardId) {
        return getOwnedCount(cardId, "Normal") + getOwnedCount(cardId, "Foil") + getOwnedCount(cardId, "Holo");
    }

    static void addClanXP(int xp) {
        std::string clan = Mod::get()->getSavedValue<std::string>("joined_clan", "");
        if (!clan.empty()) {
            int cur = Mod::get()->getSavedValue<int>("clan_xp", 0);
            Mod::get()->setSavedValue("clan_xp", cur + xp);
        }
    }

    static std::vector<PulledCard> openBoosterPack() {
        int packs = getPacksAvailable();
        if (packs <= 0) return {};

        if (packs == 5) {
            Mod::get()->setSavedValue("last_recharge_ts", static_cast<int64_t>(std::time(nullptr)));
        }
        Mod::get()->setSavedValue("packs_available", packs - 1);
        Mod::get()->setSavedValue("total_packs_opened", Mod::get()->getSavedValue<int>("total_packs_opened", 0) + 1);
        addClanXP(25);

        static std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<int> rarityDist(1, 1000);
        std::uniform_int_distribution<int> finishDist(1, 100);

        const auto& pool = getPool();
        std::vector<PulledCard> results;

        for (int i = 0; i < 5; ++i) {
            int r = rarityDist(rng);
            std::string targetRarity = "Common";
            if (r <= 5) targetRarity = "God";
            else if (r <= 30) targetRarity = "Mythic";
            else if (r <= 80) targetRarity = "Legendary";
            else if (r <= 200) targetRarity = "Epic";
            else if (r <= 450 || i == 4) targetRarity = "Rare";
            else if (r <= 750) targetRarity = "Uncommon";

            std::vector<DemonCard> candidates;
            for (const auto& c : pool) {
                if (getRarityForRank(c.aredlRank).name == targetRarity) {
                    candidates.push_back(c);
                }
            }
            if (candidates.empty()) candidates = pool;

            std::uniform_int_distribution<size_t> pick(0, candidates.size() - 1);
            DemonCard chosen = candidates[pick(rng)];

            int f = finishDist(rng);
            std::string finish = "Normal";
            if (f <= 6) finish = "Holo";
            else if (f <= 22) finish = "Foil";

            int prev = getOwnedCount(chosen.id, finish);
            modifyOwnedCount(chosen.id, finish, 1);

            results.push_back({chosen, finish, prev == 0});
        }

        return results;
    }

    static std::string createTradeCode(int cardId, const std::string& finish) {
        int fCode = (finish == "Holo") ? 3 : ((finish == "Foil") ? 2 : 1);
        int chk = (cardId * 17 + fCode * 31) % 97;
        return fmt::format("GDG-{}-{}-{:02d}", cardId, fCode, chk);
    }

    static bool redeemTradeCode(const std::string& rawCode, std::string& outMsg) {
        std::string code = rawCode;
        code.erase(std::remove_if(code.begin(), code.end(), ::isspace), code.end());
        std::transform(code.begin(), code.end(), code.begin(), ::toupper);

        if (code.rfind("GDG-", 0) != 0) {
            outMsg = "Invalid Trade Code format! Must start with GDG-";
            return false;
        }
        if (Mod::get()->getSavedValue<bool>("used_trade_" + code, false)) {
            outMsg = "You already claimed this Trade Code!";
            return false;
        }

        int cardId = 0, fCode = 0, chk = -1;
        if (sscanf(code.c_str(), "GDG-%d-%d-%d", &cardId, &fCode, &chk) != 3) {
            outMsg = "Corrupted Trade Code.";
            return false;
        }

        int expectedChk = (cardId * 17 + fCode * 31) % 97;
        if (chk != expectedChk || fCode < 1 || fCode > 3) {
            outMsg = "Invalid Trade Code checksum!";
            return false;
        }

        const DemonCard* card = findCardById(cardId);
        if (!card) {
            outMsg = "Unknown Demon ID in Trade Code.";
            return false;
        }

        std::string finish = (fCode == 3) ? "Holo" : ((fCode == 2) ? "Foil" : "Normal");
        Mod::get()->setSavedValue("used_trade_" + code, true);
        modifyOwnedCount(cardId, finish, 1);
        addClanXP(15);

        outMsg = fmt::format("Trade Complete! Received <cy>{} {}</c>!", finish, card->name);
        return true;
    }
};

class DemonGachaLayer : public CCLayerColor {
protected:
    CCLayer* m_contentLayer = nullptr;
    CCLabelBMFont* m_packStatusLabel = nullptr;
    CCTextInputNode* m_codeInput = nullptr;
    CCTextInputNode* m_tradeInput = nullptr;
    int m_binderPage = 0;

    bool init() override {
        if (!CCLayerColor::initWithColor({0, 0, 0, 195})) return false;

        this->setKeypadEnabled(true);
        this->setTouchEnabled(true);

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto bg = CCScale9Sprite::create("GJ_square02.png");
        bg->setContentSize({530.f, 305.f});
        bg->setPosition(winSize / 2.f);
        this->addChild(bg);

        auto headerBar = CCScale9Sprite::create("GJ_square05.png");
        headerBar->setContentSize({510.f, 34.f});
        headerBar->setPosition({winSize.width / 2.f, winSize.height / 2.f + 130.f});
        this->addChild(headerBar);

        auto title = CCLabelBMFont::create("EXTREME DEMON GACHA", "goldFont.fnt");
        title->setScale(0.78f);
        title->setPosition(headerBar->getPosition());
        this->addChild(title);

        auto topMenu = CCMenu::create();
        topMenu->setPosition({0.f, 0.f});
        this->addChild(topMenu);

        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.9f);
        auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(DemonGachaLayer::onClose));
        closeBtn->setPosition({winSize.width / 2.f - 258.f, winSize.height / 2.f + 144.f});
        topMenu->addChild(closeBtn);

        struct TabDef { const char* label; SEL_MenuHandler cb; const char* tex; };
        std::vector<TabDef> tabs = {
            {"Packs",  menu_selector(DemonGachaLayer::onTabPacks),  "GJ_button_01.png"},
            {"Binder", menu_selector(DemonGachaLayer::onTabBinder), "GJ_button_04.png"},
            {"Trade",  menu_selector(DemonGachaLayer::onTabTrade),  "GJ_button_02.png"},
            {"Clans",  menu_selector(DemonGachaLayer::onTabClans),  "GJ_button_05.png"},
            {"Codes",  menu_selector(DemonGachaLayer::onTabCodes),  "GJ_button_03.png"}
        };

        float tabStartX = winSize.width / 2.f - 196.f;
        for (size_t i = 0; i < tabs.size(); ++i) {
            auto spr = ButtonSprite::create(tabs[i].label, 82, true, "bigFont.fnt", tabs[i].tex, 26.f, 0.42f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, tabs[i].cb);
            btn->setPosition({tabStartX + i * 98.f, winSize.height / 2.f + 94.f});
            topMenu->addChild(btn);
        }

        m_packStatusLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_packStatusLabel->setScale(0.78f);
        m_packStatusLabel->setPosition({winSize.width / 2.f, winSize.height / 2.f - 138.f});
        this->addChild(m_packStatusLabel);

        m_contentLayer = CCLayer::create();
        this->addChild(m_contentLayer);

        this->schedule(schedule_selector(DemonGachaLayer::updateStatus), 1.0f);
        this->updateStatus(0.f);
        this->showPackScreen({});

        return true;
    }

    CCTextInputNode* createInputBox(CCPoint pos, float width, const char* placeholder) {
        auto boxBg = CCScale9Sprite::create("square02b_001.png");
        boxBg->setContentSize({width, 32.f});
        boxBg->setColor({0, 0, 0});
        boxBg->setOpacity(150);
        boxBg->setPosition(pos);
        m_contentLayer->addChild(boxBg);

        auto input = CCTextInputNode::create(width - 12.f, 28.f, placeholder, "bigFont.fnt");
        input->setPosition(pos);
        input->setLabelPlaceholderColor({160, 160, 160});
        input->setLabelPlaceholderScale(0.45f);
        input->setMaxLabelScale(0.5f);
        input->setAllowedChars("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-");
        m_contentLayer->addChild(input, 5);
        return input;
    }

    void updateStatus(float) {
        int packs = GachaDB::getPacksAvailable();
        int totalOpened = Mod::get()->getSavedValue<int>("total_packs_opened", 0);
        int secs = GachaDB::getSecondsUntilNextPack();
        std::string clan = Mod::get()->getSavedValue<std::string>("joined_clan", "No Clan");

        std::string status = (packs >= 5)
            ? fmt::format("Packs: {}/5 (MAX)  |  Opened: {}  |  Clan: {}", packs, totalOpened, clan)
            : fmt::format("Packs: {}/5 (Next: {}m {:02d}s)  |  Opened: {}  |  Clan: {}", packs, secs / 60, secs % 60, totalOpened, clan);
        m_packStatusLabel->setString(status.c_str());
    }

    CCNode* createCardNode(const DemonCard& card, const std::string& finish, bool isNew, int count, bool showViewBtn) {
        auto rStyle = GachaDB::getRarityForRank(card.aredlRank);

        auto container = CCNode::create();
        container->setContentSize({88.f, 134.f});

        auto cardBg = CCScale9Sprite::create("GJ_square01.png");
        cardBg->setContentSize({86.f, 132.f});
        cardBg->setColor(rStyle.color);
        cardBg->setPosition({44.f, 67.f});
        container->addChild(cardBg);

        auto innerBg = CCScale9Sprite::create("square02b_001.png");
        innerBg->setContentSize({76.f, 122.f});
        innerBg->setColor({28, 22, 18});
        innerBg->setOpacity(235);
        innerBg->setPosition({44.f, 67.f});
        container->addChild(innerBg);

        auto rankLbl = CCLabelBMFont::create(fmt::format("#{}", card.aredlRank).c_str(), "goldFont.fnt");
        rankLbl->setScale(0.42f);
        rankLbl->setPosition({44.f, 118.f});
        container->addChild(rankLbl);

        auto demonIcon = CCSprite::createWithSpriteFrameName("diffIcon_06_btn_001.png");
        demonIcon->setScale(0.95f);
        demonIcon->setPosition({44.f, 86.f});
        container->addChild(demonIcon);

        std::string finText = finish == "Normal" ? rStyle.name : fmt::format("{} {}", finish, rStyle.name);
        auto rarLbl = CCLabelBMFont::create(finText.c_str(), "bigFont.fnt");
        rarLbl->setScale(0.24f);
        rarLbl->limitLabelWidth(70.f, 0.24f, 0.14f);
        rarLbl->setColor(rStyle.color);
        rarLbl->setPosition({44.f, 58.f});
        container->addChild(rarLbl);

        auto nameLbl = CCLabelBMFont::create(card.name.c_str(), "bigFont.fnt");
        nameLbl->setScale(0.32f);
        nameLbl->limitLabelWidth(70.f, 0.32f, 0.16f);
        nameLbl->setPosition({44.f, 44.f});
        container->addChild(nameLbl);

        auto creatorLbl = CCLabelBMFont::create(fmt::format("by {}", card.creator).c_str(), "chatFont.fnt");
        creatorLbl->setScale(0.48f);
        creatorLbl->limitLabelWidth(70.f, 0.48f, 0.24f);
        creatorLbl->setPosition({44.f, 33.f});
        container->addChild(creatorLbl);

        if (isNew) {
            auto newLbl = CCLabelBMFont::create("NEW!", "goldFont.fnt");
            newLbl->setScale(0.4f);
            newLbl->setPosition({44.f, 18.f});
            container->addChild(newLbl);
        } else if (count > 0 && !showViewBtn) {
            auto cntLbl = CCLabelBMFont::create(fmt::format("x{}", count).c_str(), "bigFont.fnt");
            cntLbl->setScale(0.3f);
            cntLbl->setPosition({44.f, 18.f});
            container->addChild(cntLbl);
        }

        if (showViewBtn && count > 0) {
            auto menu = CCMenu::create();
            menu->setPosition({0.f, 0.f});
            container->addChild(menu);

            auto viewSpr = ButtonSprite::create(fmt::format("PLAY ({}x)", count).c_str(), 62, true, "bigFont.fnt", "GJ_button_01.png", 17.f, 0.28f);
            auto viewBtn = CCMenuItemSpriteExtra::create(viewSpr, this, menu_selector(DemonGachaLayer::onViewLevel));
            viewBtn->setTag(card.id);
            viewBtn->setPosition({44.f, 16.f});
            menu->addChild(viewBtn);
        }

        return container;
    }

    void resetContent() {
        m_contentLayer->removeAllChildren();
        m_codeInput = nullptr;
        m_tradeInput = nullptr;
    }

    void showPackScreen(const std::vector<PulledCard>& pulled) {
        resetContent();
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto tray = CCScale9Sprite::create("square02b_001.png");
        tray->setContentSize({500.f, 158.f});
        tray->setColor({115, 62, 28});
        tray->setPosition({winSize.width / 2.f, winSize.height / 2.f - 4.f});
        m_contentLayer->addChild(tray);

        if (pulled.empty()) {
            auto prompt = CCLabelBMFont::create("Click OPEN PACK below to pull 5 Extreme Demon cards!", "bigFont.fnt");
            prompt->setScale(0.4f);
            prompt->setPosition({winSize.width / 2.f, winSize.height / 2.f + 16.f});
            m_contentLayer->addChild(prompt);

            auto tiers = CCLabelBMFont::create("#1 God | #2-10 Mythic | #11-25 Leg | #26-50 Epic | #51-250 Rare | #251-750 Unc | #751+ Com", "chatFont.fnt");
            tiers->setScale(0.55f);
            tiers->setColor({255, 225, 130});
            tiers->setPosition({winSize.width / 2.f, winSize.height / 2.f - 4.f});
            m_contentLayer->addChild(tiers);

            auto tip = CCLabelBMFont::create("(Beat any Demon in-game to earn +1 instant bonus pack & +50 Clan XP!)", "chatFont.fnt");
            tip->setScale(0.65f);
            tip->setPosition({winSize.width / 2.f, winSize.height / 2.f - 24.f});
            m_contentLayer->addChild(tip);
        } else {
            float startX = winSize.width / 2.f - 188.f;
            for (size_t i = 0; i < pulled.size(); ++i) {
                auto cardNode = createCardNode(pulled[i].card, pulled[i].finish, pulled[i].isNew, 1, false);
                cardNode->setPosition({startX + i * 94.f - 44.f, winSize.height / 2.f - 71.f});
                m_contentLayer->addChild(cardNode);
            }
        }

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_contentLayer->addChild(menu);

        auto openSpr = ButtonSprite::create("OPEN PACK (5 CARDS)", 185, true, "bigFont.fnt", "GJ_button_01.png", 32.f, 0.52f);
        auto openBtn = CCMenuItemSpriteExtra::create(openSpr, this, menu_selector(DemonGachaLayer::onOpenPackClick));
        openBtn->setPosition({winSize.width / 2.f, winSize.height / 2.f - 106.f});
        menu->addChild(openBtn);
    }

    void showBinderScreen() {
        resetContent();
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto tray = CCScale9Sprite::create("square02b_001.png");
        tray->setContentSize({500.f, 168.f});
        tray->setColor({115, 62, 28});
        tray->setPosition({winSize.width / 2.f, winSize.height / 2.f - 10.f});
        m_contentLayer->addChild(tray);

        const auto& pool = GachaDB::getPool();
        int perPage = 5;
        int maxPages = (static_cast<int>(pool.size()) + perPage - 1) / perPage;
        m_binderPage = std::clamp(m_binderPage, 0, maxPages - 1);

        int startIdx = m_binderPage * perPage;
        float startX = winSize.width / 2.f - 188.f;

        for (int i = 0; i < perPage && (startIdx + i) < static_cast<int>(pool.size()); ++i) {
            const auto& card = pool[startIdx + i];
            int totalOwned = GachaDB::getTotalOwnedForDemon(card.id);

            std::string bestFinish = "Normal";
            if (GachaDB::getOwnedCount(card.id, "Holo") > 0) bestFinish = "Holo";
            else if (GachaDB::getOwnedCount(card.id, "Foil") > 0) bestFinish = "Foil";

            auto node = createCardNode(card, bestFinish, false, totalOwned, true);
            node->setPosition({startX + i * 94.f - 44.f, winSize.height / 2.f - 78.f});
            m_contentLayer->addChild(node);
        }

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_contentLayer->addChild(menu);

        auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        prevSpr->setScale(0.68f);
        auto prevBtn = CCMenuItemSpriteExtra::create(prevSpr, this, menu_selector(DemonGachaLayer::onPrevPage));
        prevBtn->setPosition({winSize.width / 2.f - 236.f, winSize.height / 2.f - 10.f});
        menu->addChild(prevBtn);

        auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        nextSpr->setFlipX(true);
        nextSpr->setScale(0.68f);
        auto nextBtn = CCMenuItemSpriteExtra::create(nextSpr, this, menu_selector(DemonGachaLayer::onNextPage));
        nextBtn->setPosition({winSize.width / 2.f + 236.f, winSize.height / 2.f - 10.f});
        menu->addChild(nextBtn);

        auto pageLbl = CCLabelBMFont::create(fmt::format("Binder Page {}/{}", m_binderPage + 1, maxPages).c_str(), "goldFont.fnt");
        pageLbl->setScale(0.46f);
        pageLbl->setPosition({winSize.width / 2.f, winSize.height / 2.f - 110.f});
        m_contentLayer->addChild(pageLbl);
    }

    void showTradeScreen() {
        resetContent();
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto tray = CCScale9Sprite::create("square02b_001.png");
        tray->setContentSize({500.f, 195.f});
        tray->setColor({115, 62, 28});
        tray->setPosition({winSize.width / 2.f, winSize.height / 2.f - 22.f});
        m_contentLayer->addChild(tray);

        auto sendTitle = CCLabelBMFont::create("SEND CARD (Generates Trade Code from a Duplicate)", "goldFont.fnt");
        sendTitle->setScale(0.46f);
        sendTitle->setPosition({winSize.width / 2.f, winSize.height / 2.f + 56.f});
        m_contentLayer->addChild(sendTitle);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_contentLayer->addChild(menu);

        auto exportSpr = ButtonSprite::create("Export Duplicate to Clipboard", 240, true, "bigFont.fnt", "GJ_button_02.png", 28.f, 0.38f);
        auto exportBtn = CCMenuItemSpriteExtra::create(exportSpr, this, menu_selector(DemonGachaLayer::onExportTrade));
        exportBtn->setPosition({winSize.width / 2.f - 85.f, winSize.height / 2.f + 24.f});
        menu->addChild(exportBtn);

        auto wonderSpr = ButtonSprite::create("Wonder Trade (1 Dupe)", 155, true, "bigFont.fnt", "GJ_button_05.png", 28.f, 0.36f);
        auto wonderBtn = CCMenuItemSpriteExtra::create(wonderSpr, this, menu_selector(DemonGachaLayer::onWonderTrade));
        wonderBtn->setPosition({winSize.width / 2.f + 145.f, winSize.height / 2.f + 24.f});
        menu->addChild(wonderBtn);

        auto recvTitle = CCLabelBMFont::create("RECEIVE CARD (Paste Friend's GDG-... Code)", "goldFont.fnt");
        recvTitle->setScale(0.46f);
        recvTitle->setPosition({winSize.width / 2.f, winSize.height / 2.f - 22.f});
        m_contentLayer->addChild(recvTitle);

        m_tradeInput = createInputBox({winSize.width / 2.f - 65.f, winSize.height / 2.f - 58.f}, 240.f, "GDG-1-3-48");

        auto claimTradeSpr = ButtonSprite::create("CLAIM TRADE", 120, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.42f);
        auto claimTradeBtn = CCMenuItemSpriteExtra::create(claimTradeSpr, this, menu_selector(DemonGachaLayer::onClaimTrade));
        claimTradeBtn->setPosition({winSize.width / 2.f + 140.f, winSize.height / 2.f - 58.f});
        menu->addChild(claimTradeBtn);
    }

    void showClanScreen() {
        resetContent();
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto tray = CCScale9Sprite::create("square02b_001.png");
        tray->setContentSize({500.f, 195.f});
        tray->setColor({115, 62, 28});
        tray->setPosition({winSize.width / 2.f, winSize.height / 2.f - 22.f});
        m_contentLayer->addChild(tray);

        std::string currentClan = Mod::get()->getSavedValue<std::string>("joined_clan", "");
        int clanXP = Mod::get()->getSavedValue<int>("clan_xp", 0);
        int clanRank = 1 + (clanXP / 100);

        std::string headerStr = currentClan.empty()
            ? "Pick a Demon Gacha Clan to Join!"
            : fmt::format("Active Clan: {}  |  Rank Lv.{} ({} XP)", currentClan, clanRank, clanXP);
        auto hdr = CCLabelBMFont::create(headerStr.c_str(), "goldFont.fnt");
        hdr->setScale(0.48f);
        hdr->setPosition({winSize.width / 2.f, winSize.height / 2.f + 56.f});
        m_contentLayer->addChild(hdr);

        struct ClanInfo { const char* name; const char* perk; int tag; };
        std::vector<ClanInfo> clans = {
            {"Team Grief", "Top 1 Verifiers Guild", 1},
            {"Tidal Raiders", "Wave Consistency Crew", 2},
            {"Bloodbath OG", "2.0 Classic Legends", 3},
            {"AREDL Grinders", "List Points & Mythics", 4}
        };

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_contentLayer->addChild(menu);

        for (size_t i = 0; i < clans.size(); ++i) {
            float y = winSize.height / 2.f + 24.f - i * 34.f;
            auto lbl = CCLabelBMFont::create(fmt::format("{} - {}", clans[i].name, clans[i].perk).c_str(), "bigFont.fnt");
            lbl->setScale(0.36f);
            lbl->setAnchorPoint({0.f, 0.5f});
            lbl->setPosition({winSize.width / 2.f - 225.f, y});
            m_contentLayer->addChild(lbl);

            bool isJoined = (currentClan == clans[i].name);
            auto btnSpr = ButtonSprite::create(isJoined ? "JOINED" : "JOIN", 75, true, "bigFont.fnt", isJoined ? "GJ_button_03.png" : "GJ_button_01.png", 24.f, 0.38f);
            auto btn = CCMenuItemSpriteExtra::create(btnSpr, this, menu_selector(DemonGachaLayer::onJoinClan));
            btn->setTag(clans[i].tag);
            btn->setPosition({winSize.width / 2.f + 190.f, y});
            menu->addChild(btn);
        }
    }

    void showCodeScreen() {
        resetContent();
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto tray = CCScale9Sprite::create("square02b_001.png");
        tray->setContentSize({500.f, 195.f});
        tray->setColor({115, 62, 28});
        tray->setPosition({winSize.width / 2.f, winSize.height / 2.f - 22.f});
        m_contentLayer->addChild(tray);

        auto hdr = CCLabelBMFont::create("REDEEM PROMO CODES", "goldFont.fnt");
        hdr->setScale(0.58f);
        hdr->setPosition({winSize.width / 2.f, winSize.height / 2.f + 46.f});
        m_contentLayer->addChild(hdr);

        auto hint = CCLabelBMFont::create("Try starter codes: RELEASE, SHAD0W, VETERAN, GRIEF", "chatFont.fnt");
        hint->setScale(0.72f);
        hint->setPosition({winSize.width / 2.f, winSize.height / 2.f + 18.f});
        m_contentLayer->addChild(hint);

        m_codeInput = createInputBox({winSize.width / 2.f - 65.f, winSize.height / 2.f - 28.f}, 240.f, "Enter Code...");

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_contentLayer->addChild(menu);

        auto redeemSpr = ButtonSprite::create("REDEEM", 110, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.48f);
        auto redeemBtn = CCMenuItemSpriteExtra::create(redeemSpr, this, menu_selector(DemonGachaLayer::onRedeemCode));
        redeemBtn->setPosition({winSize.width / 2.f + 130.f, winSize.height / 2.f - 28.f});
        menu->addChild(redeemBtn);
    }

    void onOpenPackClick(CCObject*) {
        if (GachaDB::getPacksAvailable() <= 0) {
            FLAlertLayer::create("Out of Packs!", "Wait for your 10-minute timer, redeem a code, or <cg>beat any Demon</c> in GD for +1 pack!", "OK")->show();
            return;
        }
        auto pulled = GachaDB::openBoosterPack();
        this->updateStatus(0.f);
        this->showPackScreen(pulled);
    }

    void onExportTrade(CCObject*) {
        for (const auto& c : GachaDB::getPool()) {
            for (const auto& fin : {"Normal", "Foil", "Holo"}) {
                if (GachaDB::getOwnedCount(c.id, fin) >= 2) {
                    GachaDB::modifyOwnedCount(c.id, fin, -1);
                    std::string code = GachaDB::createTradeCode(c.id, fin);
                    clipboard::write(code);
                    FLAlertLayer::create(
                        "Trade Code Created!",
                        fmt::format("1x <cy>{} {}</c> packed into code:\n<cg>{}</c>\n(Copied to your clipboard! Send it to a friend to claim.)", fin, c.name, code),
                        "Awesome!"
                    )->show();
                    return;
                }
            }
        }
        FLAlertLayer::create("No Duplicates!", "You need at least <cy>2 copies</c> of a card to export a duplicate for trading.", "OK")->show();
    }

    void onWonderTrade(CCObject*) {
        for (const auto& c : GachaDB::getPool()) {
            for (const auto& fin : {"Normal", "Foil", "Holo"}) {
                if (GachaDB::getOwnedCount(c.id, fin) >= 2) {
                    GachaDB::modifyOwnedCount(c.id, fin, -1);
                    static std::mt19937 rng(std::random_device{}());
                    const auto& pool = GachaDB::getPool();
                    std::uniform_int_distribution<size_t> pick(0, pool.size() - 1);
                    const auto& got = pool[pick(rng)];
                    GachaDB::modifyOwnedCount(got.id, "Normal", 1);
                    GachaDB::addClanXP(10);
                    FLAlertLayer::create(
                        "Wonder Trade!",
                        fmt::format("Sent <cr>{} {}</c> and received <cg>{}</c> (#{} AREDL)!", fin, c.name, got.name, got.aredlRank),
                        "Nice!"
                    )->show();
                    return;
                }
            }
        }
        FLAlertLayer::create("No Duplicates!", "You need at least <cy>2 copies</c> of a card to Wonder Trade a duplicate.", "OK")->show();
    }

    void onClaimTrade(CCObject*) {
        if (!m_tradeInput) return;
        std::string msg;
        bool ok = GachaDB::redeemTradeCode(m_tradeInput->getString(), msg);
        FLAlertLayer::create(ok ? "Trade Success!" : "Trade Error", msg, "OK")->show();
    }

    void onJoinClan(CCObject* sender) {
        int tag = sender->getTag();
        std::string name = "Team Grief";
        if (tag == 2) name = "Tidal Raiders";
        else if (tag == 3) name = "Bloodbath OG";
        else if (tag == 4) name = "AREDL Grinders";

        Mod::get()->setSavedValue("joined_clan", name);
        this->updateStatus(0.f);
        this->showClanScreen();
        Notification::create(fmt::format("Joined {}!", name), NotificationIcon::Success)->show();
    }

    void onRedeemCode(CCObject*) {
        if (!m_codeInput) return;
        std::string code = m_codeInput->getString();
        code.erase(std::remove_if(code.begin(), code.end(), ::isspace), code.end());
        std::transform(code.begin(), code.end(), code.begin(), ::toupper);

        if (code.empty()) return;
        if (Mod::get()->getSavedValue<bool>("code_used_" + code, false)) {
            FLAlertLayer::create("Already Claimed", "You already redeemed this promo code!", "OK")->show();
            return;
        }

        if (code == "RELEASE" || code == "SHAD0W" || code == "VETERAN") {
            Mod::get()->setSavedValue("code_used_" + code, true);
            GachaDB::addPacks(3);
            this->updateStatus(0.f);
            FLAlertLayer::create("Code Redeemed!", fmt::format("Code <cg>{}</c> granted <cy>+3 Booster Packs</c>!", code), "Claim")->show();
        } else if (code == "GRIEF") {
            Mod::get()->setSavedValue("code_used_" + code, true);
            GachaDB::modifyOwnedCount(1, "Holo", 1);
            FLAlertLayer::create("Secret God Card!", "Unlocked <cy>Holo Grief</c> (#1 AREDL - GOD Tier)!", "W!")->show();
        } else {
            FLAlertLayer::create("Invalid Code", "Unknown promo code. Try <cg>RELEASE</c>, <cg>SHAD0W</c>, <cg>VETERAN</c>, or <cg>GRIEF</c>!", "OK")->show();
        }
    }

    void onTabPacks(CCObject*)  { this->showPackScreen({}); }
    void onTabBinder(CCObject*) { this->showBinderScreen(); }
    void onTabTrade(CCObject*)  { this->showTradeScreen(); }
    void onTabClans(CCObject*)  { this->showClanScreen(); }
    void onTabCodes(CCObject*)  { this->showCodeScreen(); }
    void onPrevPage(CCObject*)  { m_binderPage--; this->showBinderScreen(); }
    void onNextPage(CCObject*)  { m_binderPage++; this->showBinderScreen(); }

    void onViewLevel(CCObject* sender) {
        if (const auto* c = GachaDB::findCardById(sender->getTag())) {
            auto searchObj = GJSearchObject::create(SearchType::Search, c->name);
            auto browser = LevelBrowserLayer::scene(searchObj);
            CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(0.3f, browser));
        }
    }

    void onClose(CCObject*) { this->removeFromParentAndCleanup(true); }
    void keyBackClicked() override { this->onClose(nullptr); }

public:
    static DemonGachaLayer* create() {
        auto ret = new DemonGachaLayer();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(GachaPlayLayer, PlayLayer) {
    void levelComplete() {
        PlayLayer::levelComplete();
        if (m_level && m_level->m_demon.value() > 0) {
            GachaDB::addPacks(1);
            GachaDB::addClanXP(50);
            Notification::create("Demon Beaten! +1 Gacha Pack & +50 Clan XP!", NotificationIcon::Success)->show();
        }
    }
};

class $modify(GachaCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;

        auto iconNode = CCNode::create();
        iconNode->setContentSize({72.f, 72.f});

        // Purple flame aura behind the demon face
        auto glow = CCSprite::createWithSpriteFrameName("particle_00_001.png");
        if (glow) {
            glow->setColor({175, 50, 255});
            glow->setScale(4.0f);
            glow->setOpacity(220);
            glow->setPosition({36.f, 42.f});
            iconNode->addChild(glow);
        }

        // Pure purple-tinted Extreme Demon face (no green box)
        auto demonSpr = CCSprite::createWithSpriteFrameName("diffIcon_06_btn_001.png");
        demonSpr->setColor({195, 130, 255});
        demonSpr->setScale(1.1f);
        demonSpr->setPosition({36.f, 42.f});
        iconNode->addChild(demonSpr);

        auto label = CCLabelBMFont::create("GACHA", "bigFont.fnt");
        label->setScale(0.36f);
        label->setColor({220, 170, 255});
        label->setPosition({36.f, 11.f});
        iconNode->addChild(label);

        auto btn = CCMenuItemSpriteExtra::create(
            iconNode,
            this,
            menu_selector(GachaCreatorLayer::onOpenGachaHub)
        );

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        btn->setPosition({winSize.width - 42.f, winSize.height / 2.f + 55.f});
        menu->addChild(btn);
        this->addChild(menu, 10);

        return true;
    }

    void onOpenGachaHub(CCObject*) {
        if (auto layer = DemonGachaLayer::create()) {
            this->addChild(layer, 100);
        }
    }
};