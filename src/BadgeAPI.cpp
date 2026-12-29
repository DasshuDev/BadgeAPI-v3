#define GEODE_DEFINE_EVENT_EXPORTS
#include <BadgeAPI.hpp>

#include "BadgeManager.hpp"

namespace badges {

void registerBadge(ZStringView id, ZStringView name, ZStringView description, BadgeCallback callback) {
    BadgeManager::get()->registerBadge(std::string(id), std::string(name), std::string(description), std::move(callback));
}

void unregisterBadge(ZStringView id) {
    BadgeManager::get()->unregisterBadge(id);
}

void showBadge(Badge const& badge, CCNode* node) {
    BadgeManager::get()->showBadge(badge, node);
}

void setName(ZStringView id, ZStringView name) {
    BadgeManager::get()->setName(id, std::string(name));
}

Result<std::string> getName(ZStringView id) {
    auto info = BadgeManager::get()->find(id);
    if (!info) return Err("Badge '{}' is not registered", id);
    return Ok(info->name);
}

void setDescription(ZStringView id, ZStringView description) {
    BadgeManager::get()->setDescription(id, std::string(description));
}

Result<std::string> getDescription(ZStringView id) {
    auto info = BadgeManager::get()->find(id);
    if (!info) return Err("Badge '{}' is not registered", id);
    return Ok(info->description);
}

void setCommentColor(ZStringView id, ccColor3B color) {
    BadgeManager::get()->setCommentColor(id, color);
}

Result<ccColor3B> getCommentColor(ZStringView id) {
    auto info = BadgeManager::get()->find(id);
    if (!info) return Err("Badge '{}' is not registered", id);
    if (!info->commentColor) return Err("Badge '{}' has no comment color", id);
    return Ok(*info->commentColor);
}

void setBadgeCallback(ZStringView id, BadgeCallback callback) {
    BadgeManager::get()->setCallback(id, std::move(callback));
}

}
