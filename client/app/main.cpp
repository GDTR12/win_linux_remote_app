#include "demo/fake_frame_provider.h"
#include "demo/fake_scene_source.h"
#include "platform/platform_input_region.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QScreen>
#include <QUrl>
#include <QWindow>

int main(int argc, char *argv[])
{
    QGuiApplication application(argc, argv);
    application.setApplicationName(QStringLiteral("MaskedRenderer Demo"));
    application.setOrganizationName(QStringLiteral("RemoteClient"));

    auto *frameProvider = new FakeFrameProvider;
    const QRect screenGeometry = application.primaryScreen()
                                     ? application.primaryScreen()->geometry()
                                     : QRect(0, 0, 1280, 720);
    const QRect availableGeometry = application.primaryScreen()
                                        ? application.primaryScreen()->availableGeometry()
                                        : screenGeometry;
    FakeSceneSource fakeScene(frameProvider, screenGeometry, availableGeometry);

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("fakeframe"), frameProvider);
    engine.rootContext()->setContextProperty(QStringLiteral("fakeScene"), &fakeScene);
    fakeScene.start();
    engine.load(QUrl(QStringLiteral("qrc:/RemoteClient/qml/Main.qml")));

    if (engine.rootObjects().isEmpty()) {
        return -1;
    }

    auto *hostWindow = qobject_cast<QWindow *>(engine.rootObjects().constFirst());
    PlatformInputRegion inputRegion;
    inputRegion.setWindow(hostWindow);
    QObject::connect(&fakeScene, &FakeSceneSource::interactiveRegionChanged,
                     &inputRegion, &PlatformInputRegion::applyRegion);
    inputRegion.applyRegion(fakeScene.interactiveRegion());

    return application.exec();
}
