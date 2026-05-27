#include "protocol/message_codec.h"
#include "protocol/messages.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSet>
#include <QTimer>
#include <QtMath>

namespace {
const QString kDemoServerName = QStringLiteral("remote_client_control_demo_v1");

class DemoControlServer final : public QObject
{
public:
    explicit DemoControlServer(QObject *parent = nullptr)
        : QObject(parent)
    {
        QLocalServer::removeServer(kDemoServerName);
        if (!m_server.listen(kDemoServerName)) {
            qFatal("Unable to listen on local demo socket: %s",
                   qPrintable(m_server.errorString()));
        }
        connect(&m_server, &QLocalServer::newConnection, this, [this]() {
            if (m_socket) {
                m_socket->disconnect(this);
                m_socket->deleteLater();
            }
            QLocalSocket *socket = m_server.nextPendingConnection();
            m_socket = socket;
            m_codec = {};
            connect(socket, &QLocalSocket::readyRead, this, [this, socket]() {
                handleMessages(m_codec.append(socket->readAll()));
            });
            connect(socket, &QLocalSocket::disconnected, this, [this, socket]() {
                if (m_socket == socket) {
                    m_socket = nullptr;
                }
            });
        });
        m_clock.start();
        m_tick.setInterval(16);
        connect(&m_tick, &QTimer::timeout, this, [this]() {
            if (m_animationRunning) {
                m_phase += 0.016;
                publishSnapshot();
            }
        });
        m_tick.start();
    }

private:
    void handleMessages(const QVector<QJsonObject> &messages)
    {
        for (const QJsonObject &message : messages) {
            const QString type = message.value("type").toString();
            if (type == QStringLiteral("hello")) {
                m_screenSize = QSize(message.value("virtualWidth").toInt(),
                                     message.value("virtualHeight").toInt());
                publishSnapshot();
            } else if (type == QStringLiteral("setProjectedWindow")) {
                const QString id = message.value("windowId").toString();
                if (message.value("projected").toBool()) {
                    m_hiddenWindows.remove(id);
                } else {
                    m_hiddenWindows.insert(id);
                }
                publishSnapshot();
            } else if (type == QStringLiteral("setSimulatedLatency")) {
                m_latencyMs = message.value("latencyMs").toInt();
            } else if (type == QStringLiteral("setAnimationRunning")) {
                m_animationRunning = message.value("running").toBool();
                publishSnapshot();
            } else {
                Protocol::PointerEvent event;
                if (Protocol::parsePointerEvent(message, &event)) {
                    handlePointerEvent(event);
                }
            }
        }
    }

    void handlePointerEvent(const Protocol::PointerEvent &event)
    {
        if (event.type == Protocol::PointerType::DragBegin) {
            Protocol::SurfaceOffer offer;
            offer.windowId = event.windowId;
            offer.streamId = QStringLiteral("drag-surface-%1").arg(event.windowId);
            offer.codec = QStringLiteral("h264-hardware-preferred");
            offer.purpose = QStringLiteral("unoccluded-drag-surface");
            send(Protocol::createSurfaceOffer(offer));
            return;
        }
        if (event.type == Protocol::PointerType::DragMove
            || event.type == Protocol::PointerType::DragEnd) {
            QTimer::singleShot(m_latencyMs, this, [this, event]() {
                if (event.sequenceId < m_acknowledgedInputSequenceId) {
                    return;
                }
                m_positions.insert(event.windowId, event.targetTopLeft);
                m_acknowledgedInputSequenceId =
                    qMax(m_acknowledgedInputSequenceId, event.sequenceId);
                publishSnapshot();
            });
        }
    }

    QVector<RemoteWindowVisual> windows() const
    {
        const qreal width = m_screenSize.width();
        const qreal height = m_screenSize.height();
        const QSizeF editorSize(qMin(680.0, width * 0.53), qMin(430.0, height * 0.56));
        const QSizeF terminalSize(qMin(510.0, width * 0.40), qMin(250.0, height * 0.34));
        const QSizeF transferSize(qMin(370.0, width * 0.30), qMin(220.0, height * 0.30));
        QVector<RemoteWindowVisual> result = {
            { "editor", "Renderer Interface - server snapshot",
              QRectF(QPointF(width * 0.10, height * 0.11), editorSize),
              QRectF(QPointF(width * 0.10, height * 0.11), editorSize),
              17.0, 1, true, QColor("#558bff") },
            { "terminal", "Remote stream debug console",
              QRectF(QPointF(width * 0.07 + (qSin(m_phase * 1.8) + 1.0) * width * 0.055,
                             height * 0.57 + qCos(m_phase * 1.3) * height * 0.035), terminalSize),
              QRectF(QPointF(width * 0.07 + (qSin(m_phase * 1.8) + 1.0) * width * 0.055,
                             height * 0.57 + qCos(m_phase * 1.3) * height * 0.035), terminalSize),
              14.0, 2, true, QColor("#30c77b") },
            { "transfer", "Frame synchronization",
              QRectF(QPointF(width * 0.58 + qSin(m_phase * 1.05) * width * 0.045,
                             height * 0.27 + qCos(m_phase * 1.25) * height * 0.05), transferSize),
              QRectF(QPointF(width * 0.58 + qSin(m_phase * 1.05) * width * 0.045,
                             height * 0.27 + qCos(m_phase * 1.25) * height * 0.05), transferSize),
              22.0, 3, true, QColor("#ffad42") }
        };
        for (RemoteWindowVisual &window : result) {
            if (m_positions.contains(window.windowId)) {
                window.sourceRect.moveTopLeft(m_positions.value(window.windowId));
                window.displayRect.moveTopLeft(m_positions.value(window.windowId));
            }
            window.visible = !m_hiddenWindows.contains(window.windowId);
        }
        return result;
    }

    void publishSnapshot()
    {
        if (!m_socket || m_screenSize.isEmpty()) {
            return;
        }
        SceneSnapshot snapshot;
        snapshot.revision = ++m_revision;
        snapshot.acknowledgedInputSequenceId = m_acknowledgedInputSequenceId;
        snapshot.presentationTimeUs = m_clock.nsecsElapsed() / 1000;
        snapshot.virtualScreenSize = m_screenSize;
        snapshot.windows = windows();
        send(Protocol::createSceneSnapshot(snapshot));
    }

    void send(const QJsonObject &message)
    {
        if (m_socket) {
            m_socket->write(MessageCodec::encode(message));
        }
    }

    QLocalServer m_server;
    QLocalSocket *m_socket = nullptr;
    MessageCodec m_codec;
    QTimer m_tick;
    QElapsedTimer m_clock;
    QSize m_screenSize = QSize(1280, 720);
    QHash<QString, QPointF> m_positions;
    QSet<QString> m_hiddenWindows;
    quint64 m_revision = 0;
    quint64 m_acknowledgedInputSequenceId = 0;
    qreal m_phase = 0.0;
    int m_latencyMs = 90;
    bool m_animationRunning = false;
};
}

int main(int argc, char *argv[])
{
    QCoreApplication application(argc, argv);
    DemoControlServer server;
    return application.exec();
}
