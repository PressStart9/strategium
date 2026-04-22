#include "client_state.h"
#include "main_window.h"

#include <QApplication>
#include <QJsonObject>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    qRegisterMetaType<strategium::client::GameStatePtr>("strategium::client::GameStatePtr");
    qRegisterMetaType<QByteArray>("QByteArray");
    qRegisterMetaType<QJsonObject>("QJsonObject");

    strategium::client::MainWindow window;
    window.showMaximized();

    return app.exec();
}
