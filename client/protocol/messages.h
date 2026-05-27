#pragma once

#include "core/scene_snapshot.h"

#include <QJsonObject>
#include <QPointF>
#include <QSize>

namespace Protocol {

inline constexpr int kVersion = 1;

enum class PointerType {
    DragBegin,
    DragMove,
    DragEnd
};

struct PointerEvent
{
    quint64 sequenceId = 0;
    PointerType type = PointerType::DragMove;
    QString windowId;
    QPointF targetTopLeft;
    qint64 timestampUs = 0;
};

struct SurfaceOffer
{
    QString windowId;
    QString streamId;
    QString codec;
    QString purpose;
    bool hardwarePreferred = true;
};

QJsonObject createHello(const QSize &virtualScreenSize);
QJsonObject createSceneSnapshot(const SceneSnapshot &snapshot);
bool parseSceneSnapshot(const QJsonObject &object, SceneSnapshot *snapshot);
QJsonObject createPointerEvent(const PointerEvent &event);
bool parsePointerEvent(const QJsonObject &object, PointerEvent *event);
QJsonObject createProjectionRequest(const QString &windowId, bool projected);
QJsonObject createLatencyRequest(int latencyMs);
QJsonObject createAnimationRequest(bool running);
QJsonObject createSurfaceOffer(const SurfaceOffer &offer);
bool parseSurfaceOffer(const QJsonObject &object, SurfaceOffer *offer);

}

