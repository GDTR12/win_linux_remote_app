#include "platform/platform_input_region.h"

#include <QGuiApplication>
#include <QWindow>

#ifdef REMOTECLIENT_X11_INPUT_REGION
#include <X11/Xlib.h>
#include <X11/extensions/Xfixes.h>
#include <X11/extensions/shape.h>

#include <vector>

struct PlatformInputRegion::X11State
{
    Display *display = nullptr;
};
#endif

PlatformInputRegion::PlatformInputRegion(QObject *parent)
    : QObject(parent)
{
#ifdef REMOTECLIENT_X11_INPUT_REGION
    m_x11 = new X11State;
    if (QGuiApplication::platformName() == QStringLiteral("xcb")) {
        m_x11->display = XOpenDisplay(nullptr);
    }
#endif
}

PlatformInputRegion::~PlatformInputRegion()
{
#ifdef REMOTECLIENT_X11_INPUT_REGION
    if (m_x11->display) {
        XCloseDisplay(m_x11->display);
    }
    delete m_x11;
#endif
}

void PlatformInputRegion::setWindow(QWindow *window)
{
    m_window = window;
}

void PlatformInputRegion::applyRegion(const QRegion &region)
{
    if (!m_window) {
        return;
    }
    if (m_hasAppliedRegion && m_appliedRegion == region) {
        return;
    }
    m_appliedRegion = region;
    m_hasAppliedRegion = true;

#ifdef REMOTECLIENT_X11_INPUT_REGION
    if (m_x11->display && m_window->winId()) {
        std::vector<XRectangle> rectangles;
        rectangles.reserve(static_cast<size_t>(region.rectCount()));
        for (const QRect &rect : region) {
            rectangles.push_back({
                static_cast<short>(rect.x()),
                static_cast<short>(rect.y()),
                static_cast<unsigned short>(rect.width()),
                static_cast<unsigned short>(rect.height())
            });
        }
        const XserverRegion xRegion = XFixesCreateRegion(
            m_x11->display, rectangles.data(), static_cast<int>(rectangles.size()));
        XFixesSetWindowShapeRegion(m_x11->display,
                                   static_cast<Window>(m_window->winId()),
                                   ShapeInput, 0, 0, xRegion);
        XFixesDestroyRegion(m_x11->display, xRegion);
        XFlush(m_x11->display);
    }
#else
    m_window->setMask(region);
#endif
}
