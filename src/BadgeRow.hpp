#pragma once

#include "BadgeManager.hpp"

class BadgeRow final : public CCMenuItemSpriteExtra {
    
public:
    static BadgeRow* create(BadgeHost const* host, float badgeHeight);
    void refresh();

private:
    bool init(BadgeHost const* host, float badgeHeight);
    void onOpen(CCObject*);

    BadgeHost const* m_host = nullptr;
    CCNode* m_container = nullptr;
    float m_badgeHeight = 0.f;
};

void placeBadge(CCNode* node, float height, CCPoint center);
