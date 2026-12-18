# Integrated TLL

A Geode mod for Geometry Dash that browses The Lounge List's Main, Challenge
and Platformer lists. In-Completion is excluded.

## Setup

1. Deploy the updated `The-Lounge-List` website, including its `api` directory.
   The server must support the existing PHP API routing and database schema.
2. Build and install the mod with Geode 5.10.1 for Geometry Dash 2.2081.
3. In the mod settings, set **The Lounge List website URL** to the site's base
   URL, including any subdirectory (for example `https://example.com/tll`).
   Open the list from the demon-list button on the level search screen.

The mod uses `GET /api/v1/tll/levels/` and optionally its `level_id` filter.
The site must be reachable from the game. The endpoint follows the site's
existing API access configuration. If the site is private, configure network
access appropriately before deployment.

Only entries with a valid positive Geometry Dash level ID can be displayed
and opened in the game. The list selector supports name search, pagination
and manual refresh. Level cells show matching TLL positions when ranking text
is enabled. The old AREDL pack screen has been removed because TLL does not
provide corresponding packs.

## Build

Set `GEODE_SDK` to the Geode SDK directory, then run

```sh
cmake -S . -B build
cmake --build build --config RelWithDebInfo --target IntegratedDemonlist
```

Package the compiled mod with the Geode CLI. The original mod was created by
[hiimjasmine00](https://gdbrowser.com/u/7466002). See [LICENSE](LICENSE).
