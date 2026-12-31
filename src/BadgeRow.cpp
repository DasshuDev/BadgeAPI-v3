#include "BadgeRow.hpp"
#include "BadgePopup.hpp"

static constexpr size_t MAX_BADGES = 3;

void placeBadge(CCNode* node, float height, CCPoint center) {
    // the badge may still be in another layout; no cleanup, to keep its
    // animations running
    node->removeFromParentAndCleanup(false);
    node->ignoreAnchorPointForPosition(false);
    node->setAnchorPoint({ .5f, .5f });
    node->setScale(height / node->getContentHeight());
    node->setPosition(center);
}

BadgeRow* BadgeRow::create(BadgeHost const* host, float badgeHeight, float peek) {
    auto ret = new BadgeRow();
    if (ret->init(host, badgeHeight, peek)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool BadgeRow::init(BadgeHost const* host, float badgeHeight, float peek) {
    m_container = CCNode::create();
    m_container->setID("container");
    m_container->setAnchorPoint({ .5f, .5f });
    m_container->setContentSize({ badgeHeight, badgeHeight });

    if (!CCMenuItemSpriteExtra::init(m_container, nullptr, this, menu_selector(BadgeRow::onOpen))) return false;

    m_host = host;
    m_badgeHeight = badgeHeight;
    m_peek = peek;
    this->setID("badges"_spr);
    return true;
}

void BadgeRow::refresh() {
    // no cleanup, to keep animations on the badges running
    m_container->removeAllChildrenWithCleanup(false);

    // the first badge is in front on the right, with the left edges of the
    // others sticking out from behind it
    float width = 0.f;
    auto const& badges = m_host->getBadges();
    auto count = static_cast<int>(std::min(badges.size(), MAX_BADGES));
    for (int i = 0; i < count; i++) {
        auto const& [id, node] = badges[i];
        placeBadge(node, m_badgeHeight, CCPointZero);

        auto left = (count - 1 - i) * m_peek;
        auto badgeWidth = node->getScaledContentWidth();
        node->setPosition({ left + badgeWidth / 2.f, m_badgeHeight / 2.f });
        node->setID(id);
        m_container->addChild(node, -i);
        width = std::max(width, left + badgeWidth);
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
