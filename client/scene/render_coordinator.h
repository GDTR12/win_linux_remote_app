#pragma once

#include "core/scene_snapshot.h"
#include "core/video_frame.h"

#include <QMap>
#include <QObject>

class RemoteSceneModel;

class RenderCoordinator final : public QObject
{
    Q_OBJECT

public:
    explicit RenderCoordinator(RemoteSceneModel *sceneModel, QObject *parent = nullptr);

    void submitSceneSnapshot(const SceneSnapshot &snapshot);
    void submitFrame(const VideoFrame &frame);

signals:
    void framePresented(quint64 frameId, qint64 presentationTimeUs);

private:
    RemoteSceneModel *m_sceneModel = nullptr;
    QMap<qint64, SceneSnapshot> m_pendingSnapshots;
};

