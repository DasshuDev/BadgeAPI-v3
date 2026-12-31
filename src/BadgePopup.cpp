#include "BadgePopup.hpp"
#include "BadgeRow.hpp"

#include <algorithm>

using namespace badges;

static constexpr CCSize POPUP_SIZE { 340.f, 230.f };
static constexpr float BADGE_HEIGHT = 60.f;
static constexpr float BADGE_PADDING = 10.f;
static constexpr float BADGE_Y = 138.f;
static constexpr float SLIDE_DURATION = .1f;

// How a badge looks depending on how many pages it is away from the current one
struct CarouselSlot {
    float offset;
    float scale;
    GLubyte opacity;
};
static constexpr CarouselSlot CAROUSEL_SLOTS[] = {
    { 0.f, 1.f, 255 },
    { 55.f, .75f, 127 },
    { 110.f, .25f, 0 },
};

BadgePopup* BadgePopup::create(BadgeHost const& source, std::string startID) {
    auto ret = new BadgePopup();
    if (ret->init(source, std::move(startID))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool BadgePopup::init(BadgeHost const& source, std::string startID) {
    if (!Popup::init(POPUP_SIZE)) return false;
    this->setID("badge-popup"_spr);
    m_currentID = std::move(startID);

    for (auto const& badge : source.getBadges()) {
        m_sourceIDs.push_back(badge.id);
    }

    auto centerX = POPUP_SIZE.width / 2.f;

    m_nameLabel = CCLabelBMFont::create("", "bigFont.fnt");
    m_nameLabel->setID("badge-name");
    m_nameLabel->setPosition({ centerX, POPUP_SIZE.height - 24.f });
    m_mainLayer->addChild(m_nameLabel);

    m_modLabel = CCLabelBMFont::create("", "goldFont.fnt");
    m_modLabel->setID("badge-mod");
    m_modLabel->setPosition({ centerX, POPUP_SIZE.height - 44.f });
    m_mainLayer->addChild(m_modLabel);

    m_description = MDTextArea::create("", { 315.f, 75.f });
    m_description->setID("badge-description");
    m_description->setPosition({ centerX, 52.f });
    m_mainLayer->addChild(m_description);

    // badges are positioned relative to the center of the carousel
    m_carousel = CCNode::create();
    m_carousel->setID("carousel");
    m_carousel->setPosition({ centerX, BADGE_Y });
    m_mainLayer->addChild(m_carousel);

    auto createArrow = [&](char const* id, float x, int delta) {
        auto sprite = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
        sprite->setFlipX(delta > 0);
        sprite->setScale(.8f);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(BadgePopup::onArrow));
        button->setID(id);
        button->setTag(delta);
        button->setPosition({ x, BADGE_Y });
        m_buttonMenu->addChild(button);
        return button;
    };
    m_prevButton = createArrow("prev-button", 30.f, -1);
    m_nextButton = createArrow("next-button", POPUP_SIZE.width - 30.f, 1);

    m_host = std::make_unique<BadgeHost>(Location::InfoPopup, [this] {
        this->updateIDs();
        this->rebuildPages();
        this->updateCarousel(false);
        this->updateInfo();
    });
    m_host->load(source.getUser(), source.getModStatus());
    return true;
}

void BadgePopup::updateIDs() {
    auto manager = BadgeManager::get();
    auto previousIndex = std::ranges::find(m_ids, m_currentID) - m_ids.begin();

    m_ids = m_sourceIDs;
    for (auto const& badge : m_host->getBadges()) {
        if (!std::ranges::contains(m_ids, badge.id)) m_ids.push_back(badge.id);
    }
    std::erase_if(m_ids, [&](auto const& id) { return !manager->find(id); });
    std::ranges::sort(m_ids, {}, [&](auto const& id) { return manager->indexOf(id); });

    // the current badge was unregistered (or nothing has been shown yet)
    if (!std::ranges::contains(m_ids, m_currentID)) {
        m_currentID = m_ids.empty() ? "" : m_ids[std::min<size_t>(previousIndex, m_ids.size() - 1)];
    }
}

void BadgePopup::rebuildPages() {
    for (auto const& page : m_pages) {
        page.render->removeFromParent();
        // no cleanup, to keep animations on the badge running
        page.container->removeAllChildrenWithCleanup(false);
    }
    m_pages.clear();

    for (auto const& [id, node] : m_host->getBadges()) {
        placeBadge(node, BADGE_HEIGHT, CCPointZero);
        auto size = node->getScaledContentSize() + CCSize { BADGE_PADDING * 2, BADGE_PADDING * 2 };
        node->setPosition(size / 2.f);

        auto container = CCNode::create();
        container->setID(id);
        container->setAnchorPoint({ .5f, .5f });
        container->setContentSize(size);
        container->addChild(node);

        // rendering to a texture lets any node fade as a whole, regardless of
        // whether it supports cascading opacity
        auto render = alpha::ui::RenderNode::create(container, true);
        m_carousel->addChild(render);
        m_pages.push_back({ id, container, render });
    }
}

void BadgePopup::updateCarousel(bool animate) {
    auto indexOf = [&](std::string const& id) {
        return static_cast<int>(std::ranges::find(m_ids, id) - m_ids.begin());
    };
    auto current = indexOf(m_currentID);

    for (auto const& page : m_pages) {
        auto distance = indexOf(page.id) - current;
        auto slotIndex = std::min<int>(std::abs(distance), std::size(CAROUSEL_SLOTS) - 1);
        auto const& slot = CAROUSEL_SLOTS[slotIndex];
        CCPoint position { distance < 0 ? -slot.offset : slot.offset, 0.f };

        auto render = page.render;
        render->stopAllActions();
        // closer badges are drawn on top
        render->setZOrder(-slotIndex);

        if (animate) {
            render->setVisible(true);
            render->runAction(CCMoveTo::create(SLIDE_DURATION, position));
            render->runAction(CCScaleTo::create(SLIDE_DURATION, slot.scale));
            auto fade = CCFadeTo::create(SLIDE_DURATION, slot.opacity);
            if (slot.opacity > 0) render->runAction(fade);
            else render->runAction(CCSequence::create(fade, CCHide::create(), nullptr));
        }
        else {
            render->setPosition(position);
            render->setScale(slot.scale);
            render->setOpacity(slot.opacity);
            render->setVisible(slot.opacity > 0);
        }
    }
}

// RobTop's mod badges, which main.cpp registers on behalf of the game
static bool isVanillaBadge(std::string_view id) {
    return id == "advisor"_spr || id == "moderator"_spr || id == "leaderboard-moderator"_spr;
}

void BadgePopup::updateInfo() {
    auto info = BadgeManager::get()->find(m_currentID);

    m_nameLabel->setString(info ? info->name.c_str() : "No badges");
    m_nameLabel->limitLabelWidth(260.f, .7f, .1f);

    std::string modName;
    if (info && isVanillaBadge(info->id)) {
        modName = "Added by: RobTop";
    }
    else if (info) {
        auto modID = info->id.substr(0, info->id.find('/'));
        auto mod = Loader::get()->getInstalledMod(modID);
        modName = fmt::format("Added by: {}", mod ? std::string(mod->getName()) : modID);
    }
    m_modLabel->setString(modName.c_str());
    m_modLabel->limitLabelWidth(260.f, .45f, .1f);

    m_description->setString(
        !info ? "" : info->description.empty() ? "No description provided." : info->description.c_str()
    );

    auto it = std::ranges::find(m_ids, m_currentID);
    m_prevButton->setVisible(it != m_ids.end() && it != m_ids.begin());
    m_nextButton->setVisible(it != m_ids.end() && it + 1 != m_ids.end());
}

void BadgePopup::changePage(int delta) {
    auto index = std::ranges::find(m_ids, m_currentID) - m_ids.begin() + delta;
    if (index < 0 || index >= static_cast<std::ptrdiff_t>(m_ids.size())) return;
    m_currentID = m_ids[index];
    this->updateCarousel(true);
    this->updateInfo();
}

void BadgePopup::onArrow(CCObject* sender) {
    this->changePage(sender->getTag());
}

void BadgePopup::keyDown(enumKeyCodes key, double timestamp) {
    switch (key) {
        case enumKeyCodes::KEY_Left:
        case enumKeyCodes::KEY_ArrowLeft:
            this->changePage(-1);
            break;
        case enumKeyCodes::KEY_Right:
        case enumKeyCodes::KEY_ArrowRight:
            this->changePage(1);
            break;
        default:
            Popup::keyDown(key, timestamp);
    }
}
