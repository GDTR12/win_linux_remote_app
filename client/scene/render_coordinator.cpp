#include "scene/render_coordinator.h"

#include "scene/remote_scene_model.h"

RenderCoordinator::RenderCoordinator(RemoteSceneModel *sceneModel, QObject *parent)
    : QObject(parent)
    , m_sceneModel(sceneModel)
{
}

void RenderCoordinator::submitSceneSnapshot(const SceneSnapshot &snapshot)
{
    m_pendingSnapshots.insert(snapshot.presentationTimeUs, snapshot);
}

void RenderCoordinator::submitFrame(const VideoFrame &frame)
{
    auto snapshot = m_pendingSnapshots.upperBound(frame.presentationTimeUs);
    if (snapshot != m_pendingSnapshots.begin()) {
        --snapshot;
        m_sceneModel->applySnapshot(snapshot.value());
        m_pendingSnapshots.erase(m_pendingSnapshots.begin(), ++snapshot);
    }
    emit framePresented(frame.frameId, frame.presentationTimeUs);
}

