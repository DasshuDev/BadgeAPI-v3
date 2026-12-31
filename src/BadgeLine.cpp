#include "BadgeLine.hpp"
#include "BadgePopup.hpp"
#include "BadgeRow.hpp"

static constexpr float BADGE_HEIGHT = 15.f;
static constexpr float GAP = 3.f;
static constexpr float MAX_WIDTH = 315.f;

// Size of half of the line, before scaling
static constexpr float HALF_LINE_WIDTH = 222.f;
static constexpr float LINE_SCALE = .8f;
// Space between the badges and the line, before scaling
static constexpr float LINE_GAP = 5.f;

BadgeLine* BadgeLine::create(BadgeHost const* host, ccBlendFunc lineBlend) {
    auto ret = new BadgeLine();
    if (ret->init(host, lineBlend)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool BadgeLine::init(BadgeHost const* host, ccBlendFunc lineBlend) {
    if (!CCNode::init()) return false;

    m_host = host;
    this->setID("badge-line"_spr);

    // the halves are anchored at the outer ends, and get shorter to make room
    auto createHalf = [&](char const* id, bool right) {
        auto sprite = CCSprite::createWithSpriteFrameName("floorLine_001.png");
        sprite->setID(id);
        sprite->setFlipX(right);
        sprite->setAnchorPoint({ right ? 1.f : 0.f, .5f });
        sprite->setPositionX(HALF_LINE_WIDTH * LINE_SCALE * (right ? 1.f : -1.f));
        sprite->setScaleX(LINE_SCALE);
        sprite->setOpacity(100);
        sprite->setBlendFunc(lineBlend);
        this->addChild(sprite);
        return sprite;
    };
    m_left = createHalf("separator-left", false);
    m_right = createHalf("separator-right", true);

    m_menu = CCMenu::create();
    m_menu->setID("badges-menu");
    m_menu->setPosition({ 0.f, 0.f });
    this->addChild(m_menu);

    return true;
}

void BadgeLine::refresh() {
    for (auto const& slot : m_slots) {
        // no cleanup, to keep animations on the badges running
        slot->removeAllChildrenWithCleanup(false);
    }
    m_slots.clear();
    m_menu->removeAllChildren();

    // any badges that don't fit can still be seen in the popup
    float width = 0.f;
    for (auto const& [id, node] : m_host->getBadges()) {
        placeBadge(node, BADGE_HEIGHT, CCPointZero);
        CCSize size { node->getScaledContentWidth(), BADGE_HEIGHT };
        auto newWidth = width + (m_slots.empty() ? 0.f : GAP) + size.width;
        if (!m_slots.empty() && newWidth > MAX_WIDTH) break;

        auto slot = CCNode::create();
        slot->setContentSize(size);
        slot->addChild(node);
        node->setPosition(size / 2.f);
        m_slots.push_back(slot);

        auto button = CCMenuItemSpriteExtra::create(slot, this, menu_selector(BadgeLine::onBadge));
        button->setID(id);
        button->setPositionX(newWidth - size.width / 2.f);
        m_menu->addChild(button);
        width = newWidth;
    }
    m_menu->setPositionX(-width / 2.f);

    auto lineWidth = std::max(0.f, HALF_LINE_WIDTH - width / 2.f / LINE_SCALE - LINE_GAP);
    for (auto half : { m_left, m_right }) {
        auto rect = half->getTextureRect();
        rect.size.width = lineWidth;
        half->setTextureRect(rect, half->isTextureRectRotated(), rect.size);
    }
}

void BadgeLine::onBadge(CCObject* sender) {
    auto id = static_cast<CCNode*>(sender)->getID();
    if (auto popup = BadgePopup::create(*m_host, std::string(id))) popup->show();
}
