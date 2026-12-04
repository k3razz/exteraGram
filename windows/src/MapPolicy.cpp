#include "MapPolicy.h"

#include <QString>

#include <cmath>

QString MapPolicy::formatCoordinates(double latitude, double longitude) {
    if (!std::isfinite(latitude) || !std::isfinite(longitude)
        || latitude < -90.0 || latitude > 90.0
        || longitude < -180.0 || longitude > 180.0) {
        return QStringLiteral("Invalid coordinates");
    }

    return QStringLiteral("%1, %2")
        .arg(latitude, 0, 'f', 6)
        .arg(longitude, 0, 'f', 6);
}
