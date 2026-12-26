#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "CameraFeed.h"
#include "PointEditor.h"
#include "RobotControl.h"
#include "RobotService.h"
#include "RobotMapImageProvider.h"
#include "ViewModels.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("Fablab"));
    QCoreApplication::setApplicationName(QStringLiteral("RobotHriQt"));

    // One font for every text: another one costs the TX2 time on the first page that shows it.
    QFontDatabase::addApplicationFont(QStringLiteral(":/assets/OpenSans-Regular.ttf"));
    QFontDatabase::addApplicationFont(QStringLiteral(":/assets/OpenSans-Semibold.ttf"));
    QFont font = app.font();
    font.setFamily(QStringLiteral("Open Sans"));
    app.setFont(font);

    RobotService robotService;
    AppViewModel appViewModel(&robotService);
    QnaViewModel qnaViewModel(&robotService);
    NavigationViewModel navigationViewModel(&robotService);
    DeliveryViewModel deliveryViewModel(&robotService);
    LabViewModel labViewModel(&robotService);
    SetupViewModel setupViewModel(&robotService);
    RobotControl robotControl(&robotService);
    PointEditor pointEditor(&robotService);
    CameraFeed cameraFeed;
    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("robotmap"),
                            new RobotMapImageProvider(&robotService, &robotControl, &pointEditor, &cameraFeed));
    engine.rootContext()->setContextProperty(QStringLiteral("app"), &appViewModel);
    engine.rootContext()->setContextProperty(QStringLiteral("qnaVm"), &qnaViewModel);
    engine.rootContext()->setContextProperty(QStringLiteral("navigationVm"), &navigationViewModel);
    engine.rootContext()->setContextProperty(QStringLiteral("deliveryVm"), &deliveryViewModel);
    engine.rootContext()->setContextProperty(QStringLiteral("labVm"), &labViewModel);
    engine.rootContext()->setContextProperty(QStringLiteral("setupVm"), &setupViewModel);
    engine.rootContext()->setContextProperty(QStringLiteral("robotVm"), &robotControl);
    engine.rootContext()->setContextProperty(QStringLiteral("pointEditor"), &pointEditor);
    engine.rootContext()->setContextProperty(QStringLiteral("cameraVm"), &cameraFeed);
    engine.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));

    if (engine.rootObjects().isEmpty())
    {
        return 1;
    }

    return app.exec();
}
