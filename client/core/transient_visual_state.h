#pragma once

#include <QRectF>
#include <QString>

struct TransientVisualState
{
    bool active = false;
    QString windowId;
    QRectF predictedDisplayRect;
    quint64 sequenceId = 0;
};

