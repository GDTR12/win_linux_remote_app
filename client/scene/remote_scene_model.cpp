#include "scene/remote_scene_model.h"

RemoteSceneModel::RemoteSceneModel(QObject *parent)
    : QObject(parent)
{
}

RemoteWindowModel *RemoteSceneModel::windowModel()
{
    return &m_displayModel;
}

quint64 RemoteSceneModel::revision() const
{
    return m_snapshot.revision;
}

const SceneSnapshot &RemoteSceneModel::authoritativeSnapshot() const
{
    return m_snapshot;
}

const QVector<RemoteWindowVisual> &RemoteSceneModel::displayWindows() const
{
    return m_displayModel.windows();
}

void RemoteSceneModel::applySnapshot(const SceneSnapshot &snapshot)
{
    const bool revisionChanged = snapshot.revision != m_snapshot.revision;
    m_snapshot = snapshot;
    rebuildDisplayWindows();
    if (revisionChanged) {
        emit this->revisionChanged();
    }
}

void RemoteSceneModel::applyTransientVisualState(const TransientVisualState &state)
{
    m_transientState = state;
    rebuildDisplayWindows();
}

void RemoteSceneModel::clearTransientVisualState()
{
    if (!m_transientState.active) {
        return;
    }
    m_transientState = {};
    rebuildDisplayWindows();
}

void RemoteSceneModel::rebuildDisplayWindows()
{
    QVector<RemoteWindowVisual> windows = m_snapshot.windows;
    if (m_transientState.active) {
        for (RemoteWindowVisual &window : windows) {
            if (window.windowId == m_transientState.windowId) {
                window.displayRect = m_transientState.predictedDisplayRect;
                break;
            }
        }
    }
    m_displayModel.replaceWindows(windows);
    emit displayWindowsChanged();
}

