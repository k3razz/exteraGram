#include "MapPolicy.h"

#include <cassert>
#include <QString>

int main() {
    assert(!MapPolicy::mapsEnabled());
    assert(!MapPolicy::shouldLoadMapTiles());
    assert(!MapPolicy::shouldRequestStaticMap());
    assert(!MapPolicy::shouldOpenEmbeddedMap());

    assert(MapPolicy::formatCoordinates(50.4501, 30.5234)
           == QStringLiteral("50.450100, 30.523400"));
    assert(MapPolicy::formatCoordinates(91.0, 0.0)
           == QStringLiteral("Invalid coordinates"));
    assert(MapPolicy::formatCoordinates(0.0, 181.0)
           == QStringLiteral("Invalid coordinates"));
    return 0;
}
