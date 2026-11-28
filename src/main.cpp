#include "mainwindow.h"
#include "thememanager.h"

#include <QApplication>
#include <QIcon>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName(QStringLiteral("Drawing App"));
    app.setApplicationVersion(QStringLiteral("1.1.0"));
    app.setOrganizationName(QStringLiteral("DrawingApp"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/app.svg")));

    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    ThemeManager::instance()->setTheme(ThemeManager::DarkTheme);

    MainWindow window;
    window.show();

    return app.exec();
}
