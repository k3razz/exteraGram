#pragma once

#include <QFrame>

class QLabel;
class QString;

class LocationPreviewWidget final : public QFrame {
    Q_OBJECT

public:
    explicit LocationPreviewWidget(double latitude, double longitude,
                                   const QString &address = {},
                                   QWidget *parent = nullptr);

private:
    QLabel *coordinates_ = nullptr;
};
