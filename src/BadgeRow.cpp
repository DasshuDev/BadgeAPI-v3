#include "BadgeRow.hpp"
#include "BadgePopup.hpp"

static constexpr size_t MAX_BADGES = 3;
static constexpr float GAP = 2.f;

void placeBadge(CCNode* node, float height, CCPoint center) {
    node->ignoreAnchorPointForPosition(false);
    node->setAnchorPoint({ .5f, .5f });
    node->setScale(height / node->getContentHeight());
    node->setPosition(center);
}

BadgeRow* BadgeRow::create(BadgeHost const* host, float badgeHeight) {
    auto ret = new BadgeRow();
    if (ret->init(host, badgeHeight)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool BadgeRow::init(BadgeHost const* host, float badgeHeight) {
    m_container = CCNode::create();
    m_container->setID("container");
    m_container->setAnchorPoint({ .5f, .5f });
    m_container->setContentSize({ badgeHeight, badgeHeight });

    if (!CCMenuItemSpriteExtra::init(m_container, nullptr, this, menu_selector(BadgeRow::onOpen))) return false;

    m_host = host;
    m_badgeHeight = badgeHeight;
    this->setID("badges"_spr);
    return true;
}

void BadgeRow::refresh() {
    // no cleanup, to keep animations on the badges running
    m_container->removeAllChildrenWithCleanup(false);

    float width = 0.f;
    auto const& badges = m_host->getBadges();
    for (size_t i = 0; i < std::min(badges.size(), MAX_BADGES); i++) {
        auto const& [id, node] = badges[i];
        if (i > 0) width += GAP;

        placeBadge(node, m_badgeHeight, CCPointZero);
        auto badgeWidth = node->getScaledContentWidth();
        node->setPosition({ width + badgeWidth / 2.f, m_badgeHeight / 2.f });
        node->setID(id);
        m_container->addChild(node);
        width += badgeWidth;
    }

    CCSize size { width, m_badgeHeight };
    m_container->setContentSize(size);
    m_container->setPosition(size / 2.f);
    this->setContentSize(size);
}

void BadgeRow::onOpen(CCObject*) {
    if (m_host->getBadges().empty()) return;
    if (auto popup = BadgePopup::create(*m_host)) popup->show();
}
