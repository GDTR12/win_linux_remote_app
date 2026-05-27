#include "selection/app_switcher_model.h"

#include "core/remote_window_model.h"

#include <QCursor>
#include <QPainterPath>

namespace {
QRectF createDockTriggerRect(const QRect &screenGeometry, const QRect &availableGeometry,
                             QString *description)
{
    const QRect available = availableGeometry.translated(-screenGeometry.topLeft());
    const int width = screenGeometry.width();
    const int height = screenGeometry.height();
    const int leftInset = qMax(0, available.left());
    const int topInset = qMax(0, available.top());
    const int rightInset = qMax(0, width - available.right() - 1);
    const int bottomInset = qMax(0, height - available.bottom() - 1);
    const int maximumInset = qMax(qMax(leftInset, rightInset), qMax(topInset, bottomInset));

    if (maximumInset == leftInset && leftInset > 0) {
        *description = QStringLiteral("left dock (%1 px)").arg(leftInset);
        return QRectF(0, 0, leftInset, height);
    }
    if (maximumInset == rightInset && rightInset > 0) {
        *description = QStringLiteral("right dock (%1 px)").arg(rightInset);
        return QRectF(width - rightInset, 0, rightInset, height);
    }
    if (maximumInset == topInset && topInset > 0) {
        *description = QStringLiteral("top dock (%1 px)").arg(topInset);
        return QRectF(0, 0, width, topInset);
    }
    if (maximumInset == bottomInset && bottomInset > 0) {
        *description = QStringLiteral("bottom dock (%1 px)").arg(bottomInset);
        return QRectF(0, height - bottomInset, width, bottomInset);
    }

    *description = QStringLiteral("bottom edge fallback");
    return QRectF(0, height - 6, width, 6);
}

QRectF createPanelRect(const QRect &screenGeometry, const QRect &availableGeometry)
{
    const QRect available = availableGeometry.translated(-screenGeometry.topLeft());
    const qreal width = qMin(780.0, qMax(440.0, available.width() - 40.0));
    const qreal height = 184.0;
    const qreal x = available.x() + (available.width() - width) / 2.0;
    const qreal y = qMax(qreal(18.0), qreal(available.bottom()) - height - 18.0);
    return QRectF(x, y, width, height);
}
}

AppSwitcherModel::AppSwitcherModel(RemoteWindowModel *windowModel, const QRect &screenGeometry,
                                   const QRect &availableGeometry, QObject *parent)
    : QObject(parent)
    , m_windowModel(windowModel)
    , m_screenGeometry(screenGeometry)
    , m_dockTriggerDescription()
    , m_dockTriggerRect(createDockTriggerRect(screenGeometry, availableGeometry,
                                              &m_dockTriggerDescription))
    , m_panelRect(createPanelRect(screenGeometry, availableGeometry))
{
    m_pollTimer.setInterval(30);
    connect(&m_pollTimer, &QTimer::timeout, this, &AppSwitcherModel::updateHover);
    m_hideTimer.setInterval(280);
    m_hideTimer.setSingleShot(true);
    connect(&m_hideTimer, &QTimer::timeout, this, &AppSwitcherModel::hide);
}

RemoteWindowModel *AppSwitcherModel::windowModel() const
{
    return m_windowModel;
}

bool AppSwitcherModel::visible() const
{
    return m_visible;
}

QRectF AppSwitcherModel::panelRect() const
{
    return m_panelRect;
}

QString AppSwitcherModel::dockTriggerDescription() const
{
    return m_dockTriggerDescription;
}

int AppSwitcherModel::currentIndex() const
{
    return m_currentIndex;
}

QRegion AppSwitcherModel::interactiveRegion() const
{
    if (!m_visible) {
        return {};
    }
    QPainterPath panelShape;
    panelShape.addRoundedRect(m_panelRect, 22.0, 22.0);
    return QRegion(panelShape.toFillPolygon().toPolygon());
}

void AppSwitcherModel::start()
{
    m_pollTimer.start();
}

void AppSwitcherModel::requestToggleWindow(const QString &windowId)
{
    emit windowToggleRequested(windowId);
}

void AppSwitcherModel::openFromShortcut()
{
    m_keyboardMode = true;
    m_hideTimer.stop();
    if (m_visible) {
        moveSelection(1);
        return;
    }
    show();
}

void AppSwitcherModel::moveSelection(int direction)
{
    const int count = m_windowModel->rowCount();
    if (count == 0) {
        return;
    }
    const int nextIndex = (m_currentIndex + direction % count + count) % count;
    if (nextIndex == m_currentIndex) {
        return;
    }
    m_currentIndex = nextIndex;
    emit currentIndexChanged();
}

void AppSwitcherModel::activateSelection()
{
    if (!m_visible || m_currentIndex < 0 || m_currentIndex >= m_windowModel->windows().size()) {
        return;
    }
    emit windowToggleRequested(m_windowModel->windows().at(m_currentIndex).windowId);
}

void AppSwitcherModel::dismiss()
{
    hide();
}

void AppSwitcherModel::updateHover()
{
    const QPointF localPointer = QCursor::pos() - m_screenGeometry.topLeft();
    const bool onDock = m_dockTriggerRect.contains(localPointer);
    const bool onPanel = m_visible && m_panelRect.contains(localPointer);
    if (onDock || onPanel) {
        m_hideTimer.stop();
        show();
    } else if (m_visible && !m_keyboardMode && !m_hideTimer.isActive()) {
        m_hideTimer.start();
    }
}

void AppSwitcherModel::show()
{
    if (m_visible) {
        return;
    }
    m_visible = true;
    emit visibleChanged();
    emit interactiveRegionChanged();
}

void AppSwitcherModel::hide()
{
    if (!m_visible) {
        return;
    }
    m_visible = false;
    m_keyboardMode = false;
    emit visibleChanged();
    emit interactiveRegionChanged();
}
