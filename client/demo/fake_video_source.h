#pragma once

#include "core/scene_snapshot.h"
#include "core/video_frame.h"

#include <QObject>
#include <QSize>
#include <QTimer>

class FakeFrameProvider;

class FakeVideoSource final : public QObject
{
    Q_OBJECT

public:
    explicit FakeVideoSource(FakeFrameProvider *frameProvider, const QSize &frameSize,
                             QObject *parent = nullptr);

    QString frameSource() const;
    void setStreamingEnabled(bool enabled);
    void applySceneSnapshot(const SceneSnapshot &snapshot);

signals:
    void frameReady(const VideoFrame &frame);
    void frameSourceChanged();

private:
    void presentFrame();

    FakeFrameProvider *m_frameProvider = nullptr;
    QSize m_frameSize;
    QTimer m_frameTimer;
    SceneSnapshot m_snapshot;
    quint64 m_frameId = 0;
    qint64 m_presentationTimeUs = 0;
    qreal m_mediaPhase = 0.0;
    bool m_hasSnapshot = false;
    bool m_streamingEnabled = false;
};
