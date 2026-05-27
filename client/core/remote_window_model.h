#pragma once

#include "core/remote_window_visual.h"

#include <QAbstractListModel>
#include <QVector>

class RemoteWindowModel final : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        WindowIdRole = Qt::UserRole + 1,
        TitleRole,
        SourceXRole,
        SourceYRole,
        SourceWidthRole,
        SourceHeightRole,
        DisplayXRole,
        DisplayYRole,
        DisplayWidthRole,
        DisplayHeightRole,
        CornerRadiusRole,
        ZOrderRole,
        VisibleRole,
        AccentColorRole
    };
    Q_ENUM(Role)

    explicit RemoteWindowModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    const QVector<RemoteWindowVisual> &windows() const;
    void replaceWindows(const QVector<RemoteWindowVisual> &windows);

private:
    bool hasSameWindowOrder(const QVector<RemoteWindowVisual> &windows) const;

    QVector<RemoteWindowVisual> m_windows;
};

