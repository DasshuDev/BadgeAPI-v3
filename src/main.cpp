#include <BadgeAPI.hpp>
#include <Geode/Geode.hpp>

using namespace geode::prelude;
using namespace badges;

$on_mod(Loaded) {
    // RobTop's mod badges. Registered first so that they're shown first and
    // their comment colors take priority over other badges.
    registerBadge(
        "advisor"_spr,
        "Rating Advisor",
        "Advisors can <cy>suggest</c> levels for a rating, "
        "with a difficulty and a tier: <cg>Rate</c>, <cy>Feature</c>, <co>Epic</c>, <cp>Legendary</c>, or <cl>Mythic</c>. "
        "Advisor votes also carry extra weight when deciding <cr></c> difficulty.\n"
        "<cl>--------------------</c>\n"
        "<cy>Advisors cannot rate levels or moderate content.</c>\n"
        "<cy>All ratings are decided by RobTop.</c>",
        [](Badge const& badge) {
            if (badge.modStatus == ModStatus::Advisor) {
                showBadge(badge, CCSprite::createWithSpriteFrameName("modBadge_01_001.png"));
            }
        }
    );
    setCommentColor("advisor"_spr, { 200, 255, 200 });

    registerBadge(
        "moderator"_spr,
        "Moderator",
        "This user is a moderator.",
        [](Badge const& badge) {
            if (badge.modStatus == ModStatus::Moderator) {
                showBadge(badge, CCSprite::createWithSpriteFrameName("modBadge_02_001.png"));
            }
        }
    );
    setCommentColor("moderator"_spr, { 75, 255, 75 });

    // no comment color, same as in the original game
    registerBadge(
        "leaderboard-moderator"_spr,
        "Leaderboard Moderator",
        "This user is a leaderboard moderator.",
        [](Badge const& badge) {
            if (badge.modStatus == ModStatus::Leaderboard) {
                showBadge(badge, CCSprite::createWithSpriteFrameName("modBadge_03_001.png"));
            }
        }
    );

    registerBadge(
        "test"_spr,
        "Test Badge",
        "It works!",
        [](Badge const& badge) {
            showBadge(badge, CCSprite::createWithSpriteFrameName("GJ_starsIcon_001.png"));
        }
    );
}
