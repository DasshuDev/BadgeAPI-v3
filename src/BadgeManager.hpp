#pragma once

#include <BadgeAPI.hpp>
#include <Geode/Geode.hpp>

#include <functional>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

using namespace geode::prelude;

struct BadgeInfo {
    std::string id;
    std::string name;
    std::string description;
    std::optional<ccColor3B> commentColor;
    // shared so that a callback can safely replace or unregister itself
    std::shared_ptr<badges::BadgeCallback> callback;
};

struct ShownBadge {
    std::string id;
    Ref<CCNode> node;
};

// A place that shows badges for one user (a profile, comment or info popup).
// Owns the badges shown there, and calls onChange whenever they need redrawing.
class BadgeHost final {
public:
    BadgeHost(badges::Location location, std::function<void()> onChange);
    ~BadgeHost();

    BadgeHost(BadgeHost const&) = delete;
    BadgeHost& operator=(BadgeHost const&) = delete;

    // Drop the current badges and ask every registered badge about this user
    void load(GJUserScore* user, badges::ModStatus modStatus);

    std::vector<ShownBadge> const& getBadges() const { return m_badges; }
    GJUserScore* getUser() const { return m_user; }
    badges::ModStatus getModStatus() const { return m_modStatus; }

private:
    void add(std::string_view id, CCNode* node);
    void remove(std::string_view id);
    // Remove without notifying. Returns whether the badge was there
    bool erase(std::string_view id);
    void clear();
    void changed();
    bool has(std::string_view id) const;

    badges::Location m_location;
    badges::ModStatus m_modStatus = badges::ModStatus::User;
    Ref<GJUserScore> m_user;
    std::function<void()> m_onChange;
    std::vector<ShownBadge> m_badges;
    std::uint64_t m_handle = 0;
    // while loading, changes are applied once at the end instead of per badge
    bool m_loading = false;

    friend class BadgeManager;
};

class BadgeManager final {
public:
    static BadgeManager* get();

    void registerBadge(std::string id, std::string name, std::string description, badges::BadgeCallback callback);
    void unregisterBadge(std::string_view id);
    void showBadge(badges::Badge const& badge, CCNode* node);

    void setName(std::string_view id, std::string name);
    void setDescription(std::string_view id, std::string description);
    void setCommentColor(std::string_view id, ccColor3B color);
    void setCallback(std::string_view id, badges::BadgeCallback callback);

    BadgeInfo const* find(std::string_view id) const;
    // Position in registration order, which is also the display order
    size_t indexOf(std::string_view id) const;

private:
    BadgeInfo* findOrWarn(std::string_view id);
    BadgeHost* findHost(std::uint64_t handle) const;
    void request(std::uint64_t handle, std::string const& id);
    void refresh(std::string_view id);
    std::vector<std::uint64_t> hostHandles() const;

    std::vector<std::unique_ptr<BadgeInfo>> m_badges;
    std::vector<BadgeHost*> m_hosts;
    std::uint64_t m_nextHandle = 1;

    friend class BadgeHost;
};
