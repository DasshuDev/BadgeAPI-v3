#pragma once

#include "BadgeManager.hpp"

class BadgeRow final : public CCMenuItemSpriteExtra {
    
public:
    // Peek is how much of each badge sticks out from behind the one in front
    static BadgeRow* create(BadgeHost const* host, float badgeHeight, float peek);
    void refresh();

private:
    bool init(BadgeHost const* host, float badgeHeight, float peek);
    void onOpen(CCObject*);

    BadgeHost const* m_host = nullptr;
    CCNode* m_container = nullptr;
    float m_badgeHeight = 0.f;
    float m_peek = 0.f;
};

void placeBadge(CCNode* node, float height, CCPoint center);
