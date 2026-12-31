#pragma once

#include "BadgeManager.hpp"

#include <alphalaneous.alphas-ui-pack/nodes/RenderNode.hpp>

// Shows the name, description and a large version of each of a user's badges
class BadgePopup final : public Popup {
public:
    // Opens on the first badge if no ID is given
    static BadgePopup* create(BadgeHost const& source, std::string startID = "");

private:
    bool init(BadgeHost const& source, std::string startID);
    void onArrow(CCObject* sender);
    void changePage(int delta);
    void updateIDs();
    // Recreate the badges in the carousel
    void rebuildPages();
    // Move the carousel to the current badge
    void updateCarousel(bool animate);
    // Update the text and arrows to match the current badge
    void updateInfo();
    void keyDown(enumKeyCodes key, double timestamp) override;

    // Badges shown where the popup was opened from. Listed even if their mod
    // doesn't provide a node for the popup.
    std::vector<std::string> m_sourceIDs;
    std::vector<std::string> m_ids;
    std::string m_currentID;

    CCLabelBMFont* m_nameLabel = nullptr;
    CCLabelBMFont* m_modLabel = nullptr;
    MDTextArea* m_description = nullptr;
    CCMenuItemSpriteExtra* m_prevButton = nullptr;
    CCMenuItemSpriteExtra* m_nextButton = nullptr;

    // One badge in the carousel
    struct Page {
        std::string id;
        // RenderNode doesn't own the node it renders
        Ref<CCNode> container;
        alpha::ui::RenderNode* render;
    };
    std::vector<Page> m_pages;
    CCNode* m_carousel = nullptr;

    // last, so that it's destroyed before anything its callback touches
    std::unique_ptr<BadgeHost> m_host;
};
