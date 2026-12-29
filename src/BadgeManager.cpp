#include "BadgeManager.hpp"

#include <algorithm>

using namespace badges;

// Badges are decorative, and layers inside them would steal touches from the
// button they are displayed on
static void disableTouches(CCNode* node) {
    if (auto layer = typeinfo_cast<CCLayer*>(node)) {
        layer->setTouchEnabled(false);
    }
    for (auto child : node->getChildrenExt()) {
        disableTouches(child);
    }
}

BadgeHost::BadgeHost(Location location, std::function<void()> onChange)
  : m_location(location), m_onChange(std::move(onChange)) {
    BadgeManager::get()->m_hosts.push_back(this);
}

BadgeHost::~BadgeHost() {
    this->clear();
    std::erase(BadgeManager::get()->m_hosts, this);
}

void BadgeHost::load(GJUserScore* user, ModStatus modStatus) {
    auto manager = BadgeManager::get();

    // a new handle makes late showBadge calls for the previous user do nothing
    m_handle = manager->m_nextHandle++;
    m_user = user;
    m_modStatus = modStatus;
    this->clear();

    // callbacks may register or unregister badges, so iterate over a copy
    std::vector<std::string> ids;
    for (auto const& info : manager->m_badges) {
        ids.push_back(info->id);
    }

    m_loading = true;
    for (auto const& id : ids) {
        manager->request(m_handle, id);
    }
    m_loading = false;
    this->changed();
}

bool BadgeHost::has(std::string_view id) const {
    return std::ranges::any_of(m_badges, [&](auto const& badge) { return badge.id == id; });
}

void BadgeHost::add(std::string_view id, CCNode* node) {
    this->erase(id);

    // badges can be shown at any time, so keep them sorted by registration
    auto manager = BadgeManager::get();
    auto pos = std::ranges::upper_bound(
        m_badges, manager->indexOf(id), {},
        [&](auto const& badge) { return manager->indexOf(badge.id); }
    );
    m_badges.insert(pos, ShownBadge { std::string(id), node });
    this->changed();
}

void BadgeHost::remove(std::string_view id) {
    if (this->erase(id)) {
        this->changed();
    }
}

// Running actions keep their node alive, and the views don't clean up nodes
// since they may show them again, so it has to be done when letting go of them
bool BadgeHost::erase(std::string_view id) {
    auto it = std::ranges::find(m_badges, id, &ShownBadge::id);
    if (it == m_badges.end()) return false;
    it->node->cleanup();
    m_badges.erase(it);
    return true;
}

void BadgeHost::clear() {
    for (auto const& badge : m_badges) {
        badge.node->cleanup();
    }
    m_badges.clear();
}

void BadgeHost::changed() {
    if (!m_loading && m_onChange) m_onChange();
}

BadgeManager* BadgeManager::get() {
    static BadgeManager instance;
    return &instance;
}

BadgeInfo const* BadgeManager::find(std::string_view id) const {
    auto index = this->indexOf(id);
    return index < m_badges.size() ? m_badges[index].get() : nullptr;
}

size_t BadgeManager::indexOf(std::string_view id) const {
    return std::ranges::find_if(m_badges, [&](auto const& info) { return info->id == id; }) - m_badges.begin();
}

BadgeInfo* BadgeManager::findOrWarn(std::string_view id) {
    auto info = const_cast<BadgeInfo*>(this->find(id));
    if (!info) log::warn("Badge '{}' is not registered", id);
    return info;
}

BadgeHost* BadgeManager::findHost(std::uint64_t handle) const {
    auto it = std::ranges::find(m_hosts, handle, &BadgeHost::m_handle);
    return it == m_hosts.end() ? nullptr : *it;
}

std::vector<std::uint64_t> BadgeManager::hostHandles() const {
    std::vector<std::uint64_t> handles;
    for (auto host : m_hosts) {
        // hosts that haven't loaded a user yet have no handle
        if (host->m_handle) handles.push_back(host->m_handle);
    }
    return handles;
}

void BadgeManager::request(std::uint64_t handle, std::string const& id) {
    auto host = this->findHost(handle);
    auto info = this->find(id);
    if (!host || !info || !*info->callback) return;

    auto callback = info->callback;
    (*callback)(Badge {
        .id = id,
        .location = host->m_location,
        .modStatus = host->m_modStatus,
        .user = host->m_user,
        .handle = handle,
    });
}

void BadgeManager::refresh(std::string_view id) {
    for (auto handle : this->hostHandles()) {
        auto host = this->findHost(handle);
        if (host && host->has(id)) host->changed();
    }
}

void BadgeManager::registerBadge(std::string id, std::string name, std::string description, BadgeCallback callback) {
    auto slash = id.find('/');
    if (slash == std::string::npos || slash == 0 || slash + 1 == id.size()) {
        log::warn("Badge ID '{}' must be prefixed with a mod ID, like \"my-badge\"_spr", id);
        return;
    }
    if (this->find(id)) {
        log::warn("Badge '{}' is already registered", id);
        return;
    }

    m_badges.push_back(std::make_unique<BadgeInfo>(BadgeInfo {
        .id = id,
        .name = std::move(name),
        .description = std::move(description),
        .commentColor = std::nullopt,
        .callback = std::make_shared<BadgeCallback>(std::move(callback)),
    }));

    for (auto handle : this->hostHandles()) {
        this->request(handle, id);
    }
}

void BadgeManager::unregisterBadge(std::string_view idView) {
    if (!this->findOrWarn(idView)) return;

    // the view may point into the info that is about to be erased
    std::string id(idView);
    m_badges.erase(m_badges.begin() + this->indexOf(id));

    for (auto handle : this->hostHandles()) {
        if (auto host = this->findHost(handle)) host->remove(id);
    }
}

void BadgeManager::showBadge(Badge const& badge, CCNode* node) {
    // keeps the node from leaking or dying early on any path below
    Ref<CCNode> ref = node;

    if (!node) {
        log::warn("Badge '{}' was shown with a null node", badge.id);
        return;
    }
    if (!this->findOrWarn(badge.id)) return;
    if (node->getContentWidth() <= 0.f || node->getContentHeight() <= 0.f) {
        log::warn("Badge '{}' was shown with a node that has no content size", badge.id);
        return;
    }
    if (node->getParent()) {
        log::warn("Badge '{}' was shown with a node that already has a parent", badge.id);
        return;
    }

    // not a mistake, the user may have left before the badge was ready
    auto host = this->findHost(badge.handle);
    if (!host) return;

    disableTouches(node);
    host->add(badge.id, node);
}

void BadgeManager::setName(std::string_view id, std::string name) {
    if (auto info = this->findOrWarn(id)) {
        info->name = std::move(name);
        this->refresh(id);
    }
}

void BadgeManager::setDescription(std::string_view id, std::string description) {
    if (auto info = this->findOrWarn(id)) {
        info->description = std::move(description);
        this->refresh(id);
    }
}

void BadgeManager::setCommentColor(std::string_view id, ccColor3B color) {
    if (auto info = this->findOrWarn(id)) {
        info->commentColor = color;
        this->refresh(id);
    }
}

void BadgeManager::setCallback(std::string_view id, BadgeCallback callback) {
    if (auto info = this->findOrWarn(id)) {
        info->callback = std::make_shared<BadgeCallback>(std::move(callback));
    }
}
