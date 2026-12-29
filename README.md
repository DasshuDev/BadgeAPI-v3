# Badges API Plus

An easy-to-use API for adding custom badges to `ProfilePage`s and `CommentCell`s.
This mod is an API, so it has no in-game function when installed alone.
Badges API Plus is the predecessor to [Badges API](mod:jouca.badgesapi) and [Badgified](mod:dasshu.badgified) with help from Jouca.

## Setup

Add the API to your mods' dependencies in your `mod.json`:

```json
"dependencies": {
    "dasshu.badges-api-plus": ">=v1.0.0-alpha.1"
}
```

If the API is an optional dependency, wrap your calls in `waitForLoad([] { ... })`.

## Usage

```cpp
#include <dasshu.badges-api-plus/BadgeAPI.hpp>

using namespace geode::prelude;
using namespace badges;

$on_mod(Loaded) {
    registerBadge(
        "my-badge"_spr,
        "My Badge",
        "Shown in the popup that opens when the badge is clicked.",
        // Called for every profile, comment and info popup that loads
        [](Badge const& badge) {
            if (badge.user->m_accountID == 71) {
                showBadge(badge, CCSprite::createWithSpriteFrameName("GJ_starsIcon_001.png"));
            }
        }
    );
    setCommentColor("my-badge"_spr, { 255, 200, 100 });
}
```

- `showBadge` can be called for later application. For example; once a web request finishes: copy
  the `Badge` and keep it. If the profile or comment is gone by then, nothing happens.
- `badge.location` tells you where the badge will be shown, in case you want a
  more detailed sprite for `Location::InfoPopup`.
- Badges can be changed at any time with `setName`, `setDescription`,
  `setCommentColor` and `setBadgeCallback`, and removed with `unregisterBadge`.
- `getName`, `getDescription` and `getCommentColor` return a `Result`.

And just like that, youre set. **Happy badging**!