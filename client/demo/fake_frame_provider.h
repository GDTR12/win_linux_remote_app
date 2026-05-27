#pragma once

#include <QImage>
#include <QMutex>
#include <QQuickImageProvider>

class FakeFrameProvider final : public QQuickImageProvider
{
public:
    FakeFrameProvider();

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
    void setFrame(const QImage &frame);

private:
    QMutex m_mutex;
    QImage m_frame;
};

