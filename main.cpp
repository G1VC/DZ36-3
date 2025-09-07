// main.cpp : Здесь начинается и заканчивается выполнение программы.
//

#include <QApplication>
#include <QTranslator>
#include "MainWindow.h"
#include "Logger.h"
#include "ChatManager.h"
#include "NetworkManager.h"
#include "SecurityManager.h"
#include "ServerMainWindow.h"
#include "ClientMainWindow.h"
using namespace std;
// Глобальные объекты приложения
Logger logger;
ChatManager chatManager;
NetworkManager networkManager;
SecurityManager securityManager;

using namespace std;

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    // Подключение переводчиков
    QTranslator appTranslator;
    appTranslator.load("translations/my_ru.qm");
    app.installTranslator(&appTranslator);

    QTranslator qtTranslator;
    qtTranslator.load("translations/qt_ru.qm");
    app.installTranslator(&qtTranslator);

    // Проверка режима запуска
    if (argc > 1 && QString(argv[1]) == "-server") {
        // Запуск серверной части
        ServerMainWindow* serverWindow = new ServerMainWindow();
        serverWindow->show();
    }
    else {
        // Запуск клиентской части
        ClientMainWindow* clientWindow = ClientMainWindow::createClient();
        if (clientWindow) {
            clientWindow->show();
        }
        else {
            return 0;
        }
    }

    // Инициализация логгера
    Logger logger;
    logger.log("Приложение запущено");

    return app.exec();
}