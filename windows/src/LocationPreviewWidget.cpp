#include "LocationPreviewWidget.h"

#include "MapPolicy.h"

#include <QLabel>
#include <QVBoxLayout>

LocationPreviewWidget::LocationPreviewWidget(double latitude, double longitude,
                                             const QString &address,
                                             QWidget *parent)
    : QFrame(parent) {
    setObjectName(QStringLiteral("locationPreview"));
    setFrameShape(QFrame::NoFrame);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(6);

    auto *title = new QLabel(QStringLiteral("Location"));
    title->setObjectName(QStringLiteral("locationTitle"));
    layout->addWidget(title);

    coordinates_ = new QLabel(MapPolicy::formatCoordinates(latitude, longitude));
    coordinates_->setObjectName(QStringLiteral("locationCoordinates"));
    coordinates_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(coordinates_);

    if (!address.trimmed().isEmpty()) {
        auto *addressLabel = new QLabel(address);
        addressLabel->setObjectName(QStringLiteral("locationAddress"));
        addressLabel->setWordWrap(true);
        layout->addWidget(addressLabel);
    }

    auto *notice = new QLabel(QStringLiteral("Map preview is disabled. Coordinates are shown without loading map data."));
    notice->setObjectName(QStringLiteral("locationNotice"));
    notice->setWordWrap(true);
    layout->addWidget(notice);

    setStyleSheet(R"(
        QFrame#locationPreview {
            background: #202d3a;
            border: 1px solid #304253;
            border-radius: 10px;
        }
        QLabel#locationTitle {
            color: #f4f7fb;
            font-size: 14px;
            font-weight: 600;
        }
        QLabel#locationCoordinates {
            color: #83b9ed;
            font-family: Consolas, monospace;
            font-size: 13px;
        }
        QLabel#locationAddress {
            color: #e0e7ef;
            font-size: 12px;
        }
        QLabel#locationNotice {
            color: #8fa2b5;
            font-size: 11px;
        }
    )");
}
