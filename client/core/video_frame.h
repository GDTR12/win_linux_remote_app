#pragma once

#include <QSize>
#include <QString>

struct VideoFrame
{
    enum class Storage {
        CpuImage,
        HardwareSurface
    };

    quint64 frameId = 0;
    qint64 presentationTimeUs = 0;
    QSize virtualScreenSize;
    Storage storage = Storage::CpuImage;
    QString surfaceToken;
};
