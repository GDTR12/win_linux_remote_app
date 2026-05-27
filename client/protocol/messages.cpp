#include "protocol/messages.h"

#include <QJsonArray>

namespace {
QJsonObject rectToJson(const QRectF &rect)
{
    return {
        { "x", rect.x() }, { "y", rect.y() },
        { "width", rect.width() }, { "height", rect.height() }
    };
}

QRectF rectFromJson(const QJsonObject &object)
{
    return QRectF(object.value("x").toDouble(), object.value("y").toDouble(),
                  object.value("width").toDouble(), object.value("height").toDouble());
}

QString pointerTypeName(Protocol::PointerType type)
{
    switch (type) {
    case Protocol::PointerType::DragBegin:
        return QStringLiteral("dragBegin");
    case Protocol::PointerType::DragEnd:
        return QStringLiteral("dragEnd");
    case Protocol::PointerType::DragMove:
        return QStringLiteral("dragMove");
    }
    return {};
}
}

QJsonObject Protocol::createHello(const QSize &virtualScreenSize)
{
    return {
        { "type", "hello" }, { "version", kVersion },
        { "virtualWidth", virtualScreenSize.width() },
        { "virtualHeight", virtualScreenSize.height() }
    };
}

QJsonObject Protocol::createSceneSnapshot(const SceneSnapshot &snapshot)
{
    QJsonArray windows;
    for (const RemoteWindowVisual &window : snapshot.windows) {
        windows.append(QJsonObject {
            { "windowId", window.windowId },
            { "title", window.title },
            { "sourceRect", rectToJson(window.sourceRect) },
            { "displayRect", rectToJson(window.displayRect) },
            { "cornerRadius", window.cornerRadius },
            { "zOrder", window.zOrder },
            { "visible", window.visible },
            { "accentColor", window.accentColor.name(QColor::HexArgb) }
        });
    }
    return {
        { "type", "sceneSnapshot" },
        { "version", kVersion },
        { "revision", QString::number(snapshot.revision) },
        { "acknowledgedInputSequenceId", QString::number(snapshot.acknowledgedInputSequenceId) },
        { "presentationTimeUs", QString::number(snapshot.presentationTimeUs) },
        { "virtualWidth", snapshot.virtualScreenSize.width() },
        { "virtualHeight", snapshot.virtualScreenSize.height() },
        { "windows", windows }
    };
}

bool Protocol::parseSceneSnapshot(const QJsonObject &object, SceneSnapshot *snapshot)
{
    if (object.value("type").toString() != QStringLiteral("sceneSnapshot") || !snapshot) {
        return false;
    }
    snapshot->revision = object.value("revision").toString().toULongLong();
    snapshot->acknowledgedInputSequenceId =
        object.value("acknowledgedInputSequenceId").toString().toULongLong();
    snapshot->presentationTimeUs = object.value("presentationTimeUs").toString().toLongLong();
    snapshot->virtualScreenSize =
        QSize(object.value("virtualWidth").toInt(), object.value("virtualHeight").toInt());
    snapshot->windows.clear();
    for (const QJsonValue &value : object.value("windows").toArray()) {
        const QJsonObject item = value.toObject();
        snapshot->windows.append({
            item.value("windowId").toString(),
            item.value("title").toString(),
            rectFromJson(item.value("sourceRect").toObject()),
            rectFromJson(item.value("displayRect").toObject()),
            item.value("cornerRadius").toDouble(),
            item.value("zOrder").toInt(),
            item.value("visible").toBool(),
            QColor(item.value("accentColor").toString())
        });
    }
    return true;
}

QJsonObject Protocol::createPointerEvent(const PointerEvent &event)
{
    return {
        { "type", "pointerEvent" }, { "version", kVersion },
        { "eventType", pointerTypeName(event.type) },
        { "sequenceId", QString::number(event.sequenceId) },
        { "windowId", event.windowId },
        { "targetX", event.targetTopLeft.x() },
        { "targetY", event.targetTopLeft.y() },
        { "timestampUs", QString::number(event.timestampUs) }
    };
}

bool Protocol::parsePointerEvent(const QJsonObject &object, PointerEvent *event)
{
    if (object.value("type").toString() != QStringLiteral("pointerEvent") || !event) {
        return false;
    }
    const QString type = object.value("eventType").toString();
    event->type = type == QStringLiteral("dragBegin") ? PointerType::DragBegin
        : type == QStringLiteral("dragEnd") ? PointerType::DragEnd : PointerType::DragMove;
    event->sequenceId = object.value("sequenceId").toString().toULongLong();
    event->windowId = object.value("windowId").toString();
    event->targetTopLeft = QPointF(object.value("targetX").toDouble(),
                                   object.value("targetY").toDouble());
    event->timestampUs = object.value("timestampUs").toString().toLongLong();
    return true;
}

QJsonObject Protocol::createProjectionRequest(const QString &windowId, bool projected)
{
    return { { "type", "setProjectedWindow" }, { "version", kVersion },
             { "windowId", windowId }, { "projected", projected } };
}

QJsonObject Protocol::createLatencyRequest(int latencyMs)
{
    return { { "type", "setSimulatedLatency" }, { "version", kVersion },
             { "latencyMs", latencyMs } };
}

QJsonObject Protocol::createAnimationRequest(bool running)
{
    return { { "type", "setAnimationRunning" }, { "version", kVersion },
             { "running", running } };
}

QJsonObject Protocol::createSurfaceOffer(const SurfaceOffer &offer)
{
    return { { "type", "surfaceOffer" }, { "version", kVersion },
             { "windowId", offer.windowId }, { "streamId", offer.streamId },
             { "codec", offer.codec }, { "purpose", offer.purpose },
             { "hardwarePreferred", offer.hardwarePreferred } };
}

bool Protocol::parseSurfaceOffer(const QJsonObject &object, SurfaceOffer *offer)
{
    if (object.value("type").toString() != QStringLiteral("surfaceOffer") || !offer) {
        return false;
    }
    offer->windowId = object.value("windowId").toString();
    offer->streamId = object.value("streamId").toString();
    offer->codec = object.value("codec").toString();
    offer->purpose = object.value("purpose").toString();
    offer->hardwarePreferred = object.value("hardwarePreferred").toBool();
    return true;
}
