#include "transport/local_control_client.h"

namespace {
const QString kDemoServerName = QStringLiteral("remote_client_control_demo_v1");
}

LocalControlClient::LocalControlClient(const QSize &virtualScreenSize, QObject *parent)
    : QObject(parent)
    , m_virtualScreenSize(virtualScreenSize)
{
    connect(&m_socket, &QLocalSocket::connected, this, [this]() {
        send(Protocol::createHello(m_virtualScreenSize));
        emit connectionStateChanged(true);
    });
    connect(&m_socket, &QLocalSocket::disconnected, this, [this]() {
        emit connectionStateChanged(false);
    });
    connect(&m_socket, &QLocalSocket::readyRead, this, &LocalControlClient::handleReadyRead);
}

void LocalControlClient::connectToDemoServer()
{
    m_socket.connectToServer(kDemoServerName);
}

void LocalControlClient::sendPointerEvent(const Protocol::PointerEvent &event)
{
    send(Protocol::createPointerEvent(event));
}

void LocalControlClient::setProjectedWindow(const QString &windowId, bool projected)
{
    send(Protocol::createProjectionRequest(windowId, projected));
}

void LocalControlClient::setSimulatedLatency(int latencyMs)
{
    send(Protocol::createLatencyRequest(latencyMs));
}

void LocalControlClient::setAnimationRunning(bool running)
{
    send(Protocol::createAnimationRequest(running));
}

void LocalControlClient::send(const QJsonObject &message)
{
    if (m_socket.state() == QLocalSocket::ConnectedState) {
        m_socket.write(MessageCodec::encode(message));
    }
}

void LocalControlClient::handleReadyRead()
{
    for (const QJsonObject &message : m_codec.append(m_socket.readAll())) {
        SceneSnapshot snapshot;
        if (Protocol::parseSceneSnapshot(message, &snapshot)) {
            emit sceneSnapshotReceived(snapshot);
            continue;
        }
        Protocol::SurfaceOffer offer;
        if (Protocol::parseSurfaceOffer(message, &offer)) {
            emit surfaceOfferReceived(offer);
        }
    }
}

