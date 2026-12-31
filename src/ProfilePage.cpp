#include "BadgeLine.hpp"
#include "BadgeRow.hpp"

#include <Geode/modify/ProfilePage.hpp>

using namespace badges;

class $modify(BadgeProfilePage, ProfilePage) {
    struct Fields {
        std::unique_ptr<BadgeHost> m_host;
        // depending on the setting, badges are either beside or under the username
        Ref<BadgeRow> m_row;
        Ref<BadgeLine> m_line;
        bool m_statsMoved = false;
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
            fields->m_row = BadgeRow::create(fields->m_host.get(), 23.f, 3.f);
            // left of the username
            fields->m_row->setZOrder(10);
        }
        fields->m_host->load(score, static_cast<ModStatus>(score->m_modBadge));
    }

    void updateBadges() {
        auto hasBadges = !m_fields->m_host->getBadges().empty();
        auto under = Mod::get()->getSettingValue<bool>("alternative-profile-badge-design");

        // a badge can only be in one place, so remove it from the other first
        if (under) {
            this->updateBadgesBeside(false);
            this->updateBadgesUnder(hasBadges);
        }
        else {
            this->updateBadgesUnder(false);
            this->updateBadgesBeside(hasBadges);
        }
    }

    void updateBadgesUnder(bool show) {
        auto fields = m_fields.self();
        auto floorLine = typeinfo_cast<CCSprite*>(m_mainLayer->getChildByID("floor-line"));
        if (!floorLine) return;

        if (fields->m_line) {
            fields->m_line->removeFromParentAndCleanup(false);
        }
        floorLine->setVisible(!show);

        // make some room for the badges
        if (auto statsMenu = m_mainLayer->getChildByID("stats-menu"); statsMenu && show != fields->m_statsMoved) {
            statsMenu->setPositionY(statsMenu->getPositionY() + (show ? -2.5f : 2.5f));
            fields->m_statsMoved = show;
        }
        if (!show) return;

        if (!fields->m_line) {
            fields->m_line = BadgeLine::create(fields->m_host.get(), floorLine->getBlendFunc());
            fields->m_line->setZOrder(20);
        }
        fields->m_line->setPosition(floorLine->getPosition() - CCPoint { 0.f, 2.f });
        fields->m_line->refresh();
        m_mainLayer->addChild(fields->m_line);
    }

    void updateBadgesBeside(bool show) {
        auto fields = m_fields.self();
        auto menu = m_mainLayer->getChildByID("username-menu");
        if (!menu || !m_usernameLabel) return;

        fields->m_row->removeFromParentAndCleanup(false);
        if (show) {
            fields->m_row->refresh();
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
