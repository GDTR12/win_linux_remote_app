#pragma once

#include "protocol/message_codec.h"
#include "protocol/messages.h"

#include <QLocalSocket>
#include <QObject>

class LocalControlClient final : public QObject
{
    Q_OBJECT

public:
    explicit LocalControlClient(const QSize &virtualScreenSize, QObject *parent = nullptr);

    void connectToDemoServer();
    void sendPointerEvent(const Protocol::PointerEvent &event);
    void setProjectedWindow(const QString &windowId, bool projected);
    void setSimulatedLatency(int latencyMs);
    void setAnimationRunning(bool running);

signals:
    void sceneSnapshotReceived(const SceneSnapshot &snapshot);
    void surfaceOfferReceived(const Protocol::SurfaceOffer &offer);
    void connectionStateChanged(bool connected);

private:
    void send(const QJsonObject &message);
    void handleReadyRead();

    QSize m_virtualScreenSize;
    QLocalSocket m_socket;
    MessageCodec m_codec;
};

