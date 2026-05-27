#pragma once

#include <QObject>
#include <QRect>
#include <QRectF>
#include <QRegion>
#include <QTimer>

class RemoteWindowModel;

class AppSwitcherModel final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(RemoteWindowModel *windowModel READ windowModel CONSTANT)
    Q_PROPERTY(bool visible READ visible NOTIFY visibleChanged)
    Q_PROPERTY(QRectF panelRect READ panelRect CONSTANT)
    Q_PROPERTY(QString dockTriggerDescription READ dockTriggerDescription CONSTANT)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentIndexChanged)

public:
    explicit AppSwitcherModel(RemoteWindowModel *windowModel, const QRect &screenGeometry,
                              const QRect &availableGeometry, QObject *parent = nullptr);

    RemoteWindowModel *windowModel() const;
    bool visible() const;
    QRectF panelRect() const;
    QString dockTriggerDescription() const;
    int currentIndex() const;
    QRegion interactiveRegion() const;

    void start();

    Q_INVOKABLE void requestToggleWindow(const QString &windowId);
    Q_INVOKABLE void openFromShortcut();
    Q_INVOKABLE void moveSelection(int direction);
    Q_INVOKABLE void activateSelection();
    Q_INVOKABLE void dismiss();

signals:
    void visibleChanged();
    void currentIndexChanged();
    void interactiveRegionChanged();
    void windowToggleRequested(const QString &windowId);

private:
    void updateHover();
    void show();
    void hide();

    RemoteWindowModel *m_windowModel = nullptr;
    QRect m_screenGeometry;
    QString m_dockTriggerDescription;
    QRectF m_dockTriggerRect;
    QRectF m_panelRect;
    QTimer m_pollTimer;
    QTimer m_hideTimer;
    bool m_visible = false;
    bool m_keyboardMode = false;
    int m_currentIndex = 0;
};
