#pragma once

#include "core/remote_window_model.h"
#include "core/scene_snapshot.h"
#include "core/transient_visual_state.h"

#include <QObject>

class RemoteSceneModel final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(RemoteWindowModel *windowModel READ windowModel CONSTANT)
    Q_PROPERTY(quint64 revision READ revision NOTIFY revisionChanged)

public:
    explicit RemoteSceneModel(QObject *parent = nullptr);

    RemoteWindowModel *windowModel();
    quint64 revision() const;
    const SceneSnapshot &authoritativeSnapshot() const;
    const QVector<RemoteWindowVisual> &displayWindows() const;

    void applySnapshot(const SceneSnapshot &snapshot);
    void applyTransientVisualState(const TransientVisualState &state);
    void clearTransientVisualState();

signals:
    void revisionChanged();
    void displayWindowsChanged();

private:
    void rebuildDisplayWindows();

    SceneSnapshot m_snapshot;
    TransientVisualState m_transientState;
    RemoteWindowModel m_displayModel;
};

