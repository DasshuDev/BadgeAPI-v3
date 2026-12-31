#pragma once

#include "BadgeManager.hpp"

// Replaces the line under the username on profiles with one that has badges in
// the middle. Every badge is its own button, opening the info popup on it.
class BadgeLine final : public CCNode {
public:
    // The host must outlive the time the badges can be clicked
    static BadgeLine* create(BadgeHost const* host, ccBlendFunc lineBlend);

    // Rebuild from the host's current badges
    void refresh();

private:
    bool init(BadgeHost const* host, ccBlendFunc lineBlend);
    void onBadge(CCObject* sender);

    BadgeHost const* m_host = nullptr;
    CCMenu* m_menu = nullptr;
    CCSprite* m_left = nullptr;
    CCSprite* m_right = nullptr;
    // What the badge nodes are placed in, one for each button
    std::vector<Ref<CCNode>> m_slots;
};
