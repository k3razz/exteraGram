#pragma once

#include <QString>

class MapPolicy final {
public:
    // Maps are intentionally disabled in the Windows edition. Do not add a
    // provider, API key, tile source, embedded web map, or static-map request.
    static constexpr bool mapsEnabled() noexcept { return false; }
    static constexpr bool shouldLoadMapTiles() noexcept { return false; }
    static constexpr bool shouldRequestStaticMap() noexcept { return false; }
    static constexpr bool shouldOpenEmbeddedMap() noexcept { return false; }

    // Coordinates remain useful for Telegram location messages even when
    // rendering map imagery is disabled.
    static QString formatCoordinates(double latitude, double longitude);
};
