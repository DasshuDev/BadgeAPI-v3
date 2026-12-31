#include "BadgeRow.hpp"

#include <Geode/modify/CommentCell.hpp>

using namespace badges;

class $modify(BadgeCommentCell, CommentCell) {
    struct Fields {
        std::unique_ptr<BadgeHost> m_host;
        Ref<BadgeRow> m_row;
        // set once a badge has recolored the comment
        std::optional<ccColor3B> m_originalColor;
    };

    $override
    void loadFromComment(GJComment* comment) {
        // profile posts have no level and never show badges
        if (!comment || !comment->m_userScore || comment->m_levelID == 0) {
            return CommentCell::loadFromComment(comment);
        }

        // hide RobTop's badge from the game, since we show our own version
        auto modBadge = std::exchange(comment->m_modBadge, 0);
        CommentCell::loadFromComment(comment);
        comment->m_modBadge = modBadge;

        // node-ids doesn't create this menu for deleted comments
        if (!this->getUsernameMenu()) return;


        auto fields = m_fields.self();
        if (!fields->m_host) {
            fields->m_host = std::make_unique<BadgeHost>(Location::Comment, [this] { this->updateBadges(); });
            fields->m_row = BadgeRow::create(fields->m_host.get(), m_compactMode ? 12.f : 16.f, 2.f);
            // left of the username
            fields->m_row->setZOrder(-1);
        }
        fields->m_host->load(comment->m_userScore, static_cast<ModStatus>(comment->m_modBadge));
    }

    CCNode* getUsernameMenu() {
        return m_mainLayer->getChildByIDRecursive("username-menu");
    }

    void updateBadges() {
        auto fields = m_fields.self();
        auto menu = this->getUsernameMenu();
        if (!menu) return;

        fields->m_row->removeFromParentAndCleanup(false);
        fields->m_row->refresh();
        if (!fields->m_host->getBadges().empty()) {
            menu->addChild(fields->m_row);
        }
        menu->updateLayout();

        this->updateCommentColor();
    }

    void updateCommentColor() {
        auto fields = m_fields.self();

        // badges are in registration order, so the built-in mod badges take priority
        std::optional<ccColor3B> color;
        for (auto const& badge : fields->m_host->getBadges()) {
            auto info = BadgeManager::get()->find(badge.id);
            if (info && info->commentColor) {
                color = info->commentColor;
                break;
            }
        }
        if (!color && !fields->m_originalColor) return;

        // compact comments use a plain label, regular ones a text area
        if (auto label = typeinfo_cast<CCLabelBMFont*>(m_mainLayer->getChildByID("comment-text-label"))) {
            if (!fields->m_originalColor) fields->m_originalColor = label->getColor();
            label->setColor(color.value_or(*fields->m_originalColor));
        }
        else if (auto area = typeinfo_cast<TextArea*>(m_mainLayer->getChildByID("comment-text-area-label"))) {
            if (!fields->m_originalColor) fields->m_originalColor = m_comment->m_color;
            area->colorAllCharactersTo(color.value_or(*fields->m_originalColor));
        }
    }
};
