#pragma once

#include "core/remote_window_visual.h"

#include <QSize>
#include <QVector>

struct SceneSnapshot
{
    quint64 revision = 0;
    quint64 acknowledgedInputSequenceId = 0;
    qint64 presentationTimeUs = 0;
    QSize virtualScreenSize;
    QVector<RemoteWindowVisual> windows;
};
