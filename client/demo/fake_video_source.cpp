#include "demo/fake_video_source.h"

#include "demo/fake_frame_provider.h"

#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

#include <algorithm>

namespace {
constexpr int kFrameIntervalMs = 33;

void drawFakeWindow(QPainter &painter, const RemoteWindowVisual &window, qreal phase)
{
    const QRectF rect = window.sourceRect;
    const QRectF titleBar(rect.x(), rect.y(), rect.width(), 38.0);
    QPainterPath shape;
    shape.addRoundedRect(rect, window.cornerRadius, window.cornerRadius);

    painter.save();
    painter.setClipPath(shape);
    painter.fillRect(rect, QColor("#171c27"));
    painter.fillRect(titleBar, QColor("#262d3b"));
    painter.fillRect(QRectF(rect.x(), rect.y(), 5.0, rect.height()), window.accentColor);
    painter.setPen(QColor("#ecf0f6"));
    painter.setFont(QFont("Sans Serif", 11, QFont::DemiBold));
    painter.drawText(titleBar.adjusted(18, 0, -12, 0), Qt::AlignVCenter, window.title);

    const QRectF content = rect.adjusted(20, 55, -20, -18);
    if (window.windowId == "editor") {
        painter.setFont(QFont("Monospace", 10));
        const QStringList lines = {
            "class MaskedRenderer : public QQuickItem {",
            "  // snapshot + transient visual state",
            "  void submitFrame(VideoFrame frame);",
            "};",
            "",
            QString("video frame: %1").arg(qFloor(phase * 30.0))
        };
        painter.setPen(QColor("#b9c7e5"));
        qreal y = content.top() + 18.0;
        for (const QString &line : lines) {
            painter.drawText(content.left(), y, line);
            y += 24.0;
        }
    } else if (window.windowId == "terminal") {
        painter.setFont(QFont("Monospace", 10));
        painter.setPen(QColor("#9ce6bb"));
        painter.drawText(content.left(), content.top() + 20, "$ stream-client --demo");
        painter.drawText(content.left(), content.top() + 49, "scene: authoritative snapshot");
        painter.drawText(content.left(), content.top() + 78,
                         QString("frame: %1").arg(qFloor(phase * 30.0)));
    } else {
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#20283a"));
        painter.drawRoundedRect(content, 9, 9);
        const qreal progress = (qSin(phase * 1.4) + 1.0) / 2.0;
        const QRectF bar = content.adjusted(18, content.height() / 2.0, -18,
                                            -content.height() / 2.0 + 12);
        painter.setBrush(QColor("#313b50"));
        painter.drawRoundedRect(bar, 6, 6);
        painter.setBrush(window.accentColor);
        painter.drawRoundedRect(QRectF(bar.topLeft(), QSizeF(bar.width() * progress, bar.height())),
                                6, 6);
    }
    painter.restore();
}
}

FakeVideoSource::FakeVideoSource(FakeFrameProvider *frameProvider, const QSize &frameSize,
                                 QObject *parent)
    : QObject(parent)
    , m_frameProvider(frameProvider)
    , m_frameSize(frameSize)
{
    m_frameTimer.setInterval(kFrameIntervalMs);
    connect(&m_frameTimer, &QTimer::timeout, this, &FakeVideoSource::presentFrame);
}

QString FakeVideoSource::frameSource() const
{
    if (m_frameId == 0) {
        return {};
    }
    return QStringLiteral("image://fakeframe/virtual-screen/%1").arg(m_frameId);
}

void FakeVideoSource::setStreamingEnabled(bool enabled)
{
    if (m_streamingEnabled == enabled) {
        return;
    }
    m_streamingEnabled = enabled;
    if (!enabled) {
        m_frameTimer.stop();
    } else if (m_hasSnapshot && !m_frameTimer.isActive()) {
        m_frameTimer.start();
    }
}

void FakeVideoSource::applySceneSnapshot(const SceneSnapshot &snapshot)
{
    m_snapshot = snapshot;
    m_hasSnapshot = true;
    m_presentationTimeUs = qMax(m_presentationTimeUs, snapshot.presentationTimeUs);
    presentFrame();
    if (m_streamingEnabled && !m_frameTimer.isActive()) {
        m_frameTimer.start();
    }
}

void FakeVideoSource::presentFrame()
{
    if (!m_hasSnapshot || !m_streamingEnabled) {
        return;
    }

    QImage image(m_frameSize, QImage::Format_RGBA8888_Premultiplied);
    QPainter painter(&image);
    QLinearGradient desktop(0, 0, m_frameSize.width(), m_frameSize.height());
    desktop.setColorAt(0.0, QColor("#101622"));
    desktop.setColorAt(1.0, QColor("#080d15"));
    painter.fillRect(image.rect(), desktop);

    QVector<RemoteWindowVisual> sortedWindows = m_snapshot.windows;
    std::sort(sortedWindows.begin(), sortedWindows.end(), [](const auto &left, const auto &right) {
        return left.zOrder < right.zOrder;
    });
    for (const RemoteWindowVisual &window : sortedWindows) {
        if (window.visible) {
            drawFakeWindow(painter, window, m_mediaPhase);
        }
    }
    painter.end();
    m_frameProvider->setFrame(image);

    m_mediaPhase += static_cast<qreal>(kFrameIntervalMs) / 1000.0;
    m_presentationTimeUs += kFrameIntervalMs * 1000;
    VideoFrame frame;
    frame.frameId = ++m_frameId;
    frame.presentationTimeUs = m_presentationTimeUs;
    frame.virtualScreenSize = m_frameSize;
    emit frameReady(frame);
    emit frameSourceChanged();
}
