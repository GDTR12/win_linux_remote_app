#include "core/remote_window_model.h"

#include <QVariant>

RemoteWindowModel::RemoteWindowModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int RemoteWindowModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_windows.size();
}

QVariant RemoteWindowModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_windows.size()) {
        return {};
    }

    const RemoteWindowVisual &window = m_windows.at(index.row());
    switch (role) {
    case WindowIdRole:
        return window.windowId;
    case TitleRole:
        return window.title;
    case SourceXRole:
        return window.sourceRect.x();
    case SourceYRole:
        return window.sourceRect.y();
    case SourceWidthRole:
        return window.sourceRect.width();
    case SourceHeightRole:
        return window.sourceRect.height();
    case DisplayXRole:
        return window.displayRect.x();
    case DisplayYRole:
        return window.displayRect.y();
    case DisplayWidthRole:
        return window.displayRect.width();
    case DisplayHeightRole:
        return window.displayRect.height();
    case CornerRadiusRole:
        return window.cornerRadius;
    case ZOrderRole:
        return window.zOrder;
    case VisibleRole:
        return window.visible;
    case AccentColorRole:
        return window.accentColor;
    default:
        return {};
    }
}

QHash<int, QByteArray> RemoteWindowModel::roleNames() const
{
    return {
        { WindowIdRole, "windowId" },
        { TitleRole, "title" },
        { SourceXRole, "sourceX" },
        { SourceYRole, "sourceY" },
        { SourceWidthRole, "sourceWidth" },
        { SourceHeightRole, "sourceHeight" },
        { DisplayXRole, "displayX" },
        { DisplayYRole, "displayY" },
        { DisplayWidthRole, "displayWidth" },
        { DisplayHeightRole, "displayHeight" },
        { CornerRadiusRole, "cornerRadius" },
        { ZOrderRole, "zOrder" },
        { VisibleRole, "windowVisible" },
        { AccentColorRole, "accentColor" }
    };
}

const QVector<RemoteWindowVisual> &RemoteWindowModel::windows() const
{
    return m_windows;
}

void RemoteWindowModel::replaceWindows(const QVector<RemoteWindowVisual> &windows)
{
    if (!hasSameWindowOrder(windows)) {
        beginResetModel();
        m_windows = windows;
        endResetModel();
        return;
    }

    m_windows = windows;
    if (!m_windows.isEmpty()) {
        emit dataChanged(index(0), index(m_windows.size() - 1));
    }
}

bool RemoteWindowModel::hasSameWindowOrder(const QVector<RemoteWindowVisual> &windows) const
{
    if (windows.size() != m_windows.size()) {
        return false;
    }

    for (qsizetype index = 0; index < windows.size(); ++index) {
        if (windows.at(index).windowId != m_windows.at(index).windowId) {
            return false;
        }
    }
    return true;
}

