#include "demo/fake_scene_source.h"

#include "demo/fake_frame_provider.h"

#include <QPainterPath>

#include <algorithm>

FakeSceneSource::FakeSceneSource(FakeFrameProvider *frameProvider, const QRect &screenGeometry,
                                 const QRect &availableGeometry, QObject *parent)
    : QObject(parent)
    , m_screenGeometry(screenGeometry)
    , m_videoSource(frameProvider, screenGeometry.size())
    , m_sceneModel(this)
    , m_renderCoordinator(&m_sceneModel, this)
    , m_appSwitcher(m_sceneModel.windowModel(), screenGeometry, availableGeometry, this)
    , m_controlClient(QSize(screenGeometry.width(), screenGeometry.height()), this)
{
    m_statusUpdateTimer.start();
    connect(&m_sceneModel, &RemoteSceneModel::displayWindowsChanged, this, [this]() {
        emit interactiveRegionChanged(interactiveRegion());
    });
    connect(&m_appSwitcher, &AppSwitcherModel::interactiveRegionChanged, this, [this]() {
        emit interactiveRegionChanged(interactiveRegion());
        updateStatusText();
    });
    connect(&m_appSwitcher, &AppSwitcherModel::windowToggleRequested,
            this, &FakeSceneSource::requestWindowVisibilityToggle);
    connect(&m_controlClient, &LocalControlClient::sceneSnapshotReceived,
            this, &FakeSceneSource::receiveSceneSnapshot);
    connect(&m_videoSource, &FakeVideoSource::frameReady, this, [this](const VideoFrame &frame) {
        m_renderCoordinator.submitFrame(frame);
    });
    connect(&m_videoSource, &FakeVideoSource::frameSourceChanged,
            this, &FakeSceneSource::frameSourceChanged);
    connect(&m_controlClient, &LocalControlClient::connectionStateChanged, this,
            [this](bool connected) {
                m_controlConnected = connected;
                m_videoSource.setStreamingEnabled(connected);
                emit controlConnectedChanged();
                updateStatusText();
            });
    connect(&m_controlClient, &LocalControlClient::surfaceOfferReceived, this,
            [this](const Protocol::SurfaceOffer &) {
                m_dragSurfaceOffered = true;
                emit dragSurfaceOfferedChanged();
                updateStatusText();
            });
}

RemoteSceneModel *FakeSceneSource::sceneModel()
{
    return &m_sceneModel;
}

AppSwitcherModel *FakeSceneSource::appSwitcher()
{
    return &m_appSwitcher;
}

int FakeSceneSource::screenX() const
{
    return m_screenGeometry.x();
}

int FakeSceneSource::screenY() const
{
    return m_screenGeometry.y();
}

int FakeSceneSource::virtualWidth() const
{
    return m_screenGeometry.width();
}

int FakeSceneSource::virtualHeight() const
{
    return m_screenGeometry.height();
}

QString FakeSceneSource::frameSource() const
{
    return m_videoSource.frameSource();
}

QString FakeSceneSource::hoveredWindowId() const
{
    return m_hoveredWindowId;
}

QString FakeSceneSource::statusText() const
{
    return m_statusText;
}

bool FakeSceneSource::animationRunning() const
{
    return m_animationRunning;
}

int FakeSceneSource::simulatedLatencyMs() const
{
    return m_simulatedLatencyMs;
}

bool FakeSceneSource::controlConnected() const
{
    return m_controlConnected;
}

bool FakeSceneSource::dragSurfaceOffered() const
{
    return m_dragSurfaceOffered;
}

QRegion FakeSceneSource::interactiveRegion() const
{
    QRegion region;
    for (const RemoteWindowVisual &window : m_sceneModel.displayWindows()) {
        if (!window.visible) {
            continue;
        }
        QPainterPath shape;
        shape.addRoundedRect(window.displayRect, window.cornerRadius, window.cornerRadius);
        region += QRegion(shape.toFillPolygon().toPolygon());
    }
    return region + m_appSwitcher.interactiveRegion();
}

void FakeSceneSource::setPointerPosition(qreal x, qreal y)
{
    m_pointerPosition = QPointF(x, y);
    const QString nextWindowId = hitTest(m_pointerPosition);
    if (nextWindowId == m_hoveredWindowId) {
        return;
    }
    m_hoveredWindowId = nextWindowId;
    emit hoveredWindowIdChanged();
    updateStatusText();
}

void FakeSceneSource::beginPointerDrag(qreal x, qreal y)
{
    const QPointF pointer(x, y);
    const QString windowId = hitTest(pointer);
    if (windowId.isEmpty()) {
        return;
    }

    for (const RemoteWindowVisual &window : m_sceneModel.displayWindows()) {
        if (window.windowId == windowId) {
            m_draggedWindowId = windowId;
            m_dragOffset = pointer - window.displayRect.topLeft();
            m_dragReleased = false;
            m_dragEventSendTimer.invalidate();
            m_lastPredictedTopLeft = window.displayRect.topLeft();
            TransientVisualState state;
            state.active = true;
            state.windowId = windowId;
            state.predictedDisplayRect = window.displayRect;
            state.sequenceId = ++m_dragSequenceId;
            m_sceneModel.applyTransientVisualState(state);
            Protocol::PointerEvent event;
            event.sequenceId = state.sequenceId;
            event.type = Protocol::PointerType::DragBegin;
            event.windowId = windowId;
            event.targetTopLeft = window.displayRect.topLeft();
            m_controlClient.sendPointerEvent(event);
            updateStatusText();
            return;
        }
    }
}

void FakeSceneSource::updatePointerDrag(qreal x, qreal y)
{
    if (m_draggedWindowId.isEmpty()) {
        return;
    }

    QRectF predictedRect;
    for (const RemoteWindowVisual &window : m_sceneModel.displayWindows()) {
        if (window.windowId == m_draggedWindowId) {
            predictedRect = window.displayRect;
            break;
        }
    }
    predictedRect.moveTopLeft(QPointF(x, y) - m_dragOffset);

    TransientVisualState state;
    state.active = true;
    state.windowId = m_draggedWindowId;
    state.predictedDisplayRect = predictedRect;
    state.sequenceId = ++m_dragSequenceId;
    m_lastPredictedTopLeft = predictedRect.topLeft();
    m_sceneModel.applyTransientVisualState(state);

    if (m_dragEventSendTimer.isValid() && m_dragEventSendTimer.elapsed() < 16) {
        return;
    }
    Protocol::PointerEvent event;
    event.sequenceId = state.sequenceId;
    event.type = Protocol::PointerType::DragMove;
    event.windowId = m_draggedWindowId;
    event.targetTopLeft = predictedRect.topLeft();
    m_latestDragRequestId = event.sequenceId;
    m_controlClient.sendPointerEvent(event);
    m_dragEventSendTimer.restart();
}

void FakeSceneSource::endPointerDrag()
{
    if (m_draggedWindowId.isEmpty()) {
        return;
    }
    m_dragReleased = true;
    Protocol::PointerEvent event;
    event.sequenceId = ++m_dragSequenceId;
    event.type = Protocol::PointerType::DragEnd;
    event.windowId = m_draggedWindowId;
    event.targetTopLeft = m_lastPredictedTopLeft;
    m_latestDragRequestId = event.sequenceId;
    m_controlClient.sendPointerEvent(event);
    if (m_latestDragRequestId == 0) {
        m_sceneModel.clearTransientVisualState();
        m_draggedWindowId.clear();
    }
    updateStatusText();
}

void FakeSceneSource::toggleAnimation()
{
    m_animationRunning = !m_animationRunning;
    m_controlClient.setAnimationRunning(m_animationRunning);
    emit animationRunningChanged();
    updateStatusText();
}

void FakeSceneSource::cycleSimulatedLatency()
{
    if (m_simulatedLatencyMs == 0) {
        m_simulatedLatencyMs = 45;
    } else if (m_simulatedLatencyMs == 45) {
        m_simulatedLatencyMs = 90;
    } else {
        m_simulatedLatencyMs = 0;
    }
    m_controlClient.setSimulatedLatency(m_simulatedLatencyMs);
    emit simulatedLatencyChanged();
    updateStatusText();
}

void FakeSceneSource::start()
{
    m_appSwitcher.start();
    m_controlClient.connectToDemoServer();
}

void FakeSceneSource::receiveSceneSnapshot(const SceneSnapshot &snapshot)
{
    m_renderCoordinator.submitSceneSnapshot(snapshot);
    m_videoSource.applySceneSnapshot(snapshot);
    if (m_dragReleased && snapshot.acknowledgedInputSequenceId >= m_latestDragRequestId) {
        m_sceneModel.clearTransientVisualState();
        m_draggedWindowId.clear();
        m_latestDragRequestId = 0;
        m_dragSurfaceOffered = false;
        emit dragSurfaceOfferedChanged();
    }

    const QString nextWindowId = hitTest(m_pointerPosition);
    if (nextWindowId != m_hoveredWindowId) {
        m_hoveredWindowId = nextWindowId;
        emit hoveredWindowIdChanged();
    }
    updateStatusText(false);
}

void FakeSceneSource::requestWindowVisibilityToggle(const QString &windowId)
{
    for (const RemoteWindowVisual &window : m_sceneModel.displayWindows()) {
        if (window.windowId == windowId) {
            m_controlClient.setProjectedWindow(windowId, !window.visible);
            return;
        }
    }
}

QString FakeSceneSource::hitTest(const QPointF &position) const
{
    QVector<RemoteWindowVisual> sortedWindows = m_sceneModel.displayWindows();
    std::sort(sortedWindows.begin(), sortedWindows.end(), [](const auto &left, const auto &right) {
        return left.zOrder > right.zOrder;
    });
    for (const RemoteWindowVisual &window : sortedWindows) {
        if (window.visible && containsPoint(window, position)) {
            return window.windowId;
        }
    }
    return {};
}

bool FakeSceneSource::containsPoint(const RemoteWindowVisual &window, const QPointF &position) const
{
    QPainterPath shape;
    shape.addRoundedRect(window.displayRect, window.cornerRadius, window.cornerRadius);
    return shape.contains(position);
}

void FakeSceneSource::updateStatusText(bool force)
{
    if (!force && m_statusUpdateTimer.elapsed() < 200) {
        return;
    }
    const QString target = m_hoveredWindowId.isEmpty() ? QStringLiteral("none") : m_hoveredWindowId;
    const QString motion = m_animationRunning ? QStringLiteral("running") : QStringLiteral("paused");
    const QString dragging = m_draggedWindowId.isEmpty() ? QStringLiteral("none") : m_draggedWindowId;
    const QString switcher = m_appSwitcher.visible() ? QStringLiteral("shown") : QStringLiteral("hidden");
    const QString connected = m_controlConnected ? QStringLiteral("connected") : QStringLiteral("offline");
    const QString surface = m_dragSurfaceOffered ? QStringLiteral("offered") : QStringLiteral("none");
    const QString text = QStringLiteral("%1x%2 | protocol %3 | rev %4 | latency %5 ms | surface %6 | motion %7 | hit: %8 | drag: %9 | switcher: %10")
                             .arg(virtualWidth())
                             .arg(virtualHeight())
                             .arg(connected)
                             .arg(m_sceneModel.revision())
                             .arg(m_simulatedLatencyMs)
                             .arg(surface, motion, target, dragging, switcher);
    if (text == m_statusText) {
        return;
    }
    m_statusText = text;
    m_statusUpdateTimer.restart();
    emit statusTextChanged();
}
