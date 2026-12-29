#include "BadgeRow.hpp"

#include <Geode/modify/ProfilePage.hpp>

using namespace badges;

class $modify(BadgeProfilePage, ProfilePage) {
    struct Fields {
        std::unique_ptr<BadgeHost> m_host;
        Ref<BadgeRow> m_row;
    };

    $override
    void loadPageFromUserInfo(GJUserScore* score) {
        if (!score) return ProfilePage::loadPageFromUserInfo(score);

        // hide RobTop's badge from the game, since we show our own version
        auto modBadge = std::exchange(score->m_modBadge, 0);
        ProfilePage::loadPageFromUserInfo(score);
        score->m_modBadge = modBadge;

        // this runs again on the same page when the profile is refreshed
        auto fields = m_fields.self();
        if (!fields->m_host) {
            fields->m_host = std::make_unique<BadgeHost>(Location::Profile, [this] { this->updateBadges(); });
            fields->m_row = BadgeRow::create(fields->m_host.get(), 20.f);
            // left of the username
            fields->m_row->setZOrder(10);
        }
        fields->m_host->load(score, static_cast<ModStatus>(score->m_modBadge));
    }

    void updateBadges() {
        auto fields = m_fields.self();
        auto menu = m_mainLayer->getChildByID("username-menu");
        if (!menu || !m_usernameLabel) return;

        fields->m_row->removeFromParentAndCleanup(false);
        fields->m_row->refresh();
        if (!fields->m_host->getBadges().empty()) {
            menu->addChild(fields->m_row);
        }

        // these are positioned relative to the username, but in another menu
        auto oldX = m_usernameLabel->getPositionX();
        menu->updateLayout();
        auto offset = m_usernameLabel->getPositionX() - oldX;
        for (auto id : { "info-button", "copy-username-button" }) {
            if (auto button = m_buttonMenu->getChildByID(id)) {
                button->setPositionX(button->getPositionX() + offset);
            }
        }
    }
};
