#include <QtQuick>
#include <auroraapp.h>
#include "piperttsrunner.h"

int main(int argc, char *argv[])
{
    QScopedPointer<QGuiApplication> application(Aurora::Application::application(argc, argv));
    application->setOrganizationName(QStringLiteral("ru.template"));
    application->setApplicationName(QStringLiteral("piperexample"));

    QScopedPointer<QQuickView> view(Aurora::Application::createView());

    PiperTtsRunner *ttsRunner = new PiperTtsRunner(view.data());
    view->rootContext()->setContextProperty(QStringLiteral("ttsRunner"), ttsRunner);

    view->setSource(Aurora::Application::pathTo(QStringLiteral("qml/piperexample.qml")));
    view->show();

    return application->exec();
}
