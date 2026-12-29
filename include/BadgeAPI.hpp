#pragma once

#include <Geode/binding/GJUserScore.hpp>
#include <Geode/cocos/base_nodes/CCNode.h>
#include <Geode/loader/Event.hpp>
#include <Geode/loader/EventExport.hpp>
#include <Geode/loader/Loader.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/utils/ZStringView.hpp>
#include <Geode/utils/cocos.hpp>
#include <Geode/utils/function.hpp>

#include <cstdint>
#include <string>
#include <utility>

#pragma push_macro("MY_MOD_ID")
#undef MY_MOD_ID
#define MY_MOD_ID "dasshu.badges-api-plus"

/// Everything here must be called from the main thread.
namespace badges {

/// RobTop's moderator status of a user.
enum class ModStatus { User = 0, Advisor = 1, Moderator = 2, Leaderboard = 3 };

/// Where a badge is about to be shown.
enum class Location { Profile, Comment, InfoPopup };

/// A request to decide whether a badge should be shown for a user.
/// Copy it if you need to call showBadge later, e.g. after a web request.
struct Badge {
    std::string id;
    Location location;
    ModStatus modStatus;
    geode::Ref<GJUserScore> user;
    /// Identifies the place that asked for the badge. Once that place is gone,
    /// calling showBadge with this request does nothing.
    std::uint64_t handle;
};

/// Called for every profile, comment and info popup that loads.
using BadgeCallback = geode::Function<void(Badge const& badge)>;

/// Register a badge. The ID must be prefixed with your mod ID ("my-badge"_spr)
/// and must not be registered already, otherwise a warning is logged and
/// nothing happens.
GEODE_EVENT_EXPORT(void, registerBadge, (geode::ZStringView id, geode::ZStringView name, geode::ZStringView description, BadgeCallback callback), (id, name, description, std::move(callback)));

/// Unregister a badge, removing it from everywhere it is currently shown.
GEODE_EVENT_EXPORT(void, unregisterBadge, (geode::ZStringView id), (id));

/// Show a badge for a request received in a BadgeCallback. The node is scaled
/// to fit. Create a new node every time; one node can't be in two places.
GEODE_EVENT_EXPORT(void, showBadge, (Badge const& badge, cocos2d::CCNode* node), (badge, node));

GEODE_EVENT_EXPORT(void, setName, (geode::ZStringView id, geode::ZStringView name), (id, name));
GEODE_EVENT_EXPORT(geode::Result<std::string>, getName, (geode::ZStringView id), (id));

GEODE_EVENT_EXPORT(void, setDescription, (geode::ZStringView id, geode::ZStringView description), (id, description));
GEODE_EVENT_EXPORT(geode::Result<std::string>, getDescription, (geode::ZStringView id), (id));

/// Color the comments of users who have this badge.
GEODE_EVENT_EXPORT(void, setCommentColor, (geode::ZStringView id, cocos2d::ccColor3B color), (id, color));
GEODE_EVENT_EXPORT(geode::Result<cocos2d::ccColor3B>, getCommentColor, (geode::ZStringView id), (id));

/// Replace the callback of a badge. Only affects places loaded afterwards.
GEODE_EVENT_EXPORT(void, setBadgeCallback, (geode::ZStringView id, BadgeCallback callback), (id, std::move(callback)));

inline bool isLoaded() {
    return geode::Loader::get()->isModLoaded(MY_MOD_ID);
}

/// Run a function once the API is loaded; never runs if it isn't installed.
/// Only needed if your mod doesn't have the API as a required dependency.
template <class F>
void waitForLoad(F&& callback) {
    if (isLoaded()) {
        callback();
    }
    else if (auto mod = geode::Loader::get()->getInstalledMod(MY_MOD_ID)) {
        geode::ModStateEvent(geode::ModEventType::Loaded, mod)
            .listen([callback = std::forward<F>(callback)] { callback(); })
            .leak();
    }
}

}

#pragma pop_macro("MY_MOD_ID")
