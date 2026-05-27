#pragma once

#include <QObject>
#include <QRegion>

class QWindow;

class PlatformInputRegion final : public QObject
{
    Q_OBJECT

public:
    explicit PlatformInputRegion(QObject *parent = nullptr);
    ~PlatformInputRegion() override;

    void setWindow(QWindow *window);

public slots:
    void applyRegion(const QRegion &region);

private:
    QWindow *m_window = nullptr;
    QRegion m_appliedRegion;
    bool m_hasAppliedRegion = false;

#ifdef REMOTECLIENT_X11_INPUT_REGION
    struct X11State;
    X11State *m_x11 = nullptr;
#endif
};
