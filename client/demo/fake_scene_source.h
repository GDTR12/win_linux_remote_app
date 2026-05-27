#pragma once

#include "demo/fake_video_source.h"
#include "scene/remote_scene_model.h"
#include "scene/render_coordinator.h"
#include "selection/app_switcher_model.h"
#include "transport/local_control_client.h"

#include <QObject>
#include <QElapsedTimer>
#include <QRect>
#include <QRegion>

class FakeFrameProvider;

class FakeSceneSource final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(RemoteSceneModel *sceneModel READ sceneModel CONSTANT)
    Q_PROPERTY(AppSwitcherModel *appSwitcher READ appSwitcher CONSTANT)
    Q_PROPERTY(int screenX READ screenX CONSTANT)
    Q_PROPERTY(int screenY READ screenY CONSTANT)
    Q_PROPERTY(int virtualWidth READ virtualWidth CONSTANT)
    Q_PROPERTY(int virtualHeight READ virtualHeight CONSTANT)
    Q_PROPERTY(QString frameSource READ frameSource NOTIFY frameSourceChanged)
    Q_PROPERTY(QString hoveredWindowId READ hoveredWindowId NOTIFY hoveredWindowIdChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(bool animationRunning READ animationRunning NOTIFY animationRunningChanged)
    Q_PROPERTY(int simulatedLatencyMs READ simulatedLatencyMs NOTIFY simulatedLatencyChanged)
    Q_PROPERTY(bool controlConnected READ controlConnected NOTIFY controlConnectedChanged)
    Q_PROPERTY(bool dragSurfaceOffered READ dragSurfaceOffered NOTIFY dragSurfaceOfferedChanged)

public:
    explicit FakeSceneSource(FakeFrameProvider *frameProvider, const QRect &screenGeometry,
                             const QRect &availableGeometry, QObject *parent = nullptr);

    RemoteSceneModel *sceneModel();
    AppSwitcherModel *appSwitcher();
    int screenX() const;
    int screenY() const;
    int virtualWidth() const;
    int virtualHeight() const;
    QString frameSource() const;
    QString hoveredWindowId() const;
    QString statusText() const;
    bool animationRunning() const;
    int simulatedLatencyMs() const;
    bool controlConnected() const;
    bool dragSurfaceOffered() const;
    QRegion interactiveRegion() const;

    Q_INVOKABLE void setPointerPosition(qreal x, qreal y);
    Q_INVOKABLE void beginPointerDrag(qreal x, qreal y);
    Q_INVOKABLE void updatePointerDrag(qreal x, qreal y);
    Q_INVOKABLE void endPointerDrag();
    Q_INVOKABLE void toggleAnimation();
    Q_INVOKABLE void cycleSimulatedLatency();

    void start();

signals:
    void frameSourceChanged();
    void hoveredWindowIdChanged();
    void statusTextChanged();
    void animationRunningChanged();
    void simulatedLatencyChanged();
    void controlConnectedChanged();
    void dragSurfaceOfferedChanged();
    void interactiveRegionChanged(const QRegion &region);

private:
    void receiveSceneSnapshot(const SceneSnapshot &snapshot);
    void requestWindowVisibilityToggle(const QString &windowId);
    QString hitTest(const QPointF &position) const;
    bool containsPoint(const RemoteWindowVisual &window, const QPointF &position) const;
    void updateStatusText(bool force = true);

    QRect m_screenGeometry;
    FakeVideoSource m_videoSource;
    RemoteSceneModel m_sceneModel;
    RenderCoordinator m_renderCoordinator;
    AppSwitcherModel m_appSwitcher;
    LocalControlClient m_controlClient;
    QElapsedTimer m_statusUpdateTimer;
    QElapsedTimer m_dragEventSendTimer;
    QPointF m_pointerPosition = QPointF(-1, -1);
    QString m_hoveredWindowId;
    QString m_statusText;
    QString m_draggedWindowId;
    QPointF m_dragOffset;
    quint64 m_dragSequenceId = 0;
    quint64 m_latestDragRequestId = 0;
    int m_simulatedLatencyMs = 90;
    bool m_animationRunning = false;
    bool m_dragReleased = false;
    bool m_controlConnected = false;
    bool m_dragSurfaceOffered = false;
    QPointF m_lastPredictedTopLeft;
};
