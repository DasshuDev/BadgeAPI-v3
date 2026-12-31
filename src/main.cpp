#include <BadgeAPI.hpp>
#include <Geode/Geode.hpp>

using namespace geode::prelude;
using namespace badges;

$on_mod(Loaded) {
    registerBadge(
        "advisor"_spr,
        "Rating Advisor",
        "Advisors can <cy>suggest</c> levels for a rating, "
        "with a difficulty and a tier: <cg>Rate</c>, <cy>Feature</c>, "
        "<co>Epic</c>, <cp>Legendary</c>, or <cl>Mythic</c>. "
        "Advisor votes also carry extra weight when deciding <cr></c> difficulty.\n\n"
        "<cl>--------------------</c>\n\n"
        "<cy>Advisors cannot rate levels or moderate content.</c>\n\n"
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
        "Moderators can suggest levels for a rating, "
        "respond to in-game <cy>reports</c>, <cy>delete comments</c>, "
        "<cy>ban players</c> from posting, delete or relist <cy>levels</c>, "
        "unlock levels for updating, and add <cy>Newgrounds</c> artists.\n\n"
        "<cl>--------------------</c>\n\n"
        "<cy>Moderators cannot rate levels.</c>\n\n"
        "<cy>All ratings are decided by RobTop.</c>",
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
        "Leaderboard Moderators review player <cy>stats</c> and "
        "remove invalid scores from <cy>leaderboards</c>.\n\n"
        "<cl>--------------------</c>\n\n"
        "<cy>Leaderboard Moderators can only manage the leaderboards.</c>\n\n"
        "<cy>They cannot rate levels or moderate content.</c>",
        [](Badge const& badge) {
            if (badge.modStatus == ModStatus::Leaderboard) {
                showBadge(badge, CCSprite::createWithSpriteFrameName("modBadge_03_001.png"));
            }
        }
    );
}
