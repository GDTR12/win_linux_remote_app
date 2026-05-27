#include "demo/fake_frame_provider.h"

#include <QMutexLocker>

FakeFrameProvider::FakeFrameProvider()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

QImage FakeFrameProvider::requestImage(const QString &, QSize *size, const QSize &requestedSize)
{
    Q_UNUSED(requestedSize);
    QMutexLocker locker(&m_mutex);
    if (size) {
        *size = m_frame.size();
    }
    // sourceClipRect is expressed in virtual-screen pixels, so keep the full frame size.
    return m_frame;
}

void FakeFrameProvider::setFrame(const QImage &frame)
{
    QMutexLocker locker(&m_mutex);
    m_frame = frame;
}
