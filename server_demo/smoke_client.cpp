#include "protocol/message_codec.h"
#include "protocol/messages.h"

#include <QCoreApplication>
#include <QLocalSocket>
#include <QTimer>

namespace {
const QString kDemoServerName = QStringLiteral("remote_client_control_demo_v1");

class ProtocolSmokeClient final : public QObject
{
public:
    explicit ProtocolSmokeClient(QObject *parent = nullptr)
        : QObject(parent)
    {
        connect(&m_socket, &QLocalSocket::connected, this, [this]() {
            send(Protocol::createHello(QSize(1920, 1080)));
        });
        connect(&m_socket, &QLocalSocket::readyRead, this, [this]() {
            handleMessages(m_codec.append(m_socket.readAll()));
        });
        QTimer::singleShot(3000, this, []() {
            qCritical("Protocol smoke test timed out");
            QCoreApplication::exit(1);
        });
    }

    void start()
    {
        m_socket.connectToServer(kDemoServerName);
    }

private:
    void handleMessages(const QVector<QJsonObject> &messages)
    {
        for (const QJsonObject &message : messages) {
            Protocol::SurfaceOffer offer;
            if (Protocol::parseSurfaceOffer(message, &offer)) {
                m_receivedSurfaceOffer = offer.purpose == QStringLiteral("unoccluded-drag-surface");
                sendDragEnd();
                continue;
            }

            SceneSnapshot snapshot;
            if (!Protocol::parseSceneSnapshot(message, &snapshot)) {
                continue;
            }
            if (!m_dragStarted) {
                m_dragStarted = true;
                Protocol::PointerEvent event;
                event.sequenceId = 1;
                event.type = Protocol::PointerType::DragBegin;
                event.windowId = QStringLiteral("editor");
                event.targetTopLeft = QPointF(192, 119);
                send(Protocol::createPointerEvent(event));
                return;
            }
            if (snapshot.acknowledgedInputSequenceId >= 2 && !m_checkedDrag) {
                for (const RemoteWindowVisual &window : snapshot.windows) {
                    if (window.windowId == QStringLiteral("editor")
                        && window.displayRect.topLeft() == QPointF(320, 240)
                        && m_receivedSurfaceOffer) {
                        m_checkedDrag = true;
                        send(Protocol::createProjectionRequest(QStringLiteral("editor"), false));
                        return;
                    }
                }
            }
            if (m_checkedDrag) {
                for (const RemoteWindowVisual &window : snapshot.windows) {
                    if (window.windowId == QStringLiteral("editor") && !window.visible) {
                        qInfo("Protocol smoke test passed: snapshot, drag ack, surface offer, projection");
                        QCoreApplication::exit(0);
                        return;
                    }
                }
            }
        }
    }

    void sendDragEnd()
    {
        Protocol::PointerEvent event;
        event.sequenceId = 2;
        event.type = Protocol::PointerType::DragEnd;
        event.windowId = QStringLiteral("editor");
        event.targetTopLeft = QPointF(320, 240);
        send(Protocol::createPointerEvent(event));
    }

    void send(const QJsonObject &message)
    {
        m_socket.write(MessageCodec::encode(message));
    }

    QLocalSocket m_socket;
    MessageCodec m_codec;
    bool m_dragStarted = false;
    bool m_receivedSurfaceOffer = false;
    bool m_checkedDrag = false;
};
}

int main(int argc, char *argv[])
{
    QCoreApplication application(argc, argv);
    ProtocolSmokeClient client;
    client.start();
    return application.exec();
}

