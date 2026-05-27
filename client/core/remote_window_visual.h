#pragma once

#include <QColor>
#include <QRectF>
#include <QString>

struct RemoteWindowVisual
{
    QString windowId;
    QString title;
    QRectF sourceRect;
    QRectF displayRect;
    qreal cornerRadius = 0.0;
    int zOrder = 0;
    bool visible = true;
    QColor accentColor;
};

