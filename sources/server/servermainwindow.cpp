#include "servermainwindow.h"
#include "ui_servermainwindow.h"
#include "Logger.h"
#include "UserInfoDialog.h"
#include <QMessageBox>
#include <QFile>
#include <QDir>
#include <QDateTime>

ServerMainWindow::ServerMainWindow(QWidget* parent)
    : QMainWindow(parent)
    , ui(new Ui::ServerMainWindow)
    , logger(Logger())
    , updateTimer(new QTimer(this))
    , userInfoDialog(new UserInfoDialog(this))
{
    ui->setupUi(this);

    // Настройка таймера обновления
    connect(updateTimer, &QTimer::timeout, this, &ServerMainWindow::updateUserList);
    updateTimer->start(1000);

    // Подключение сигналов
    connect(ui->startServerButton, &QPushButton::clicked, this, &ServerMainWindow::startServer);
    connect(ui->stopServerButton, &QPushButton::clicked, this, &ServerMainWindow::stopServer);
    connect(ui->clearLogsButton, &QPushButton::clicked, this, &ServerMainWindow::clearLogs);
    connect(ui->actionShow_User_Info, &QAction::triggered, this, &ServerMainWindow::showUserInfo);

    // Инициализация логов
    logger.log("Сервер запущен");
}

ServerMainWindow::~ServerMainWindow()
{
    delete ui;
    delete updateTimer;
    delete userInfoDialog;
}

void ServerMainWindow::updateUserList()
{
    // Здесь должна быть реализация обновления списка пользователей
    // Пример:
    // ui->userListView->setModel(serverModel);
}

void ServerMainWindow::showUserInfo()
{
    if (ui->userListView->selectedIndexes().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Выберите пользователя");
        return;
    }

    userInfoDialog->show();
}

void ServerMainWindow::startServer()
{
    // Реализация запуска сервера
    logger.log("Сервер запущен администратором");
    ui->startServerButton->setEnabled(false);
    ui->stopServerButton->setEnabled(true);
}

void ServerMainWindow::stopServer()
{
    // Реализация остановки сервера
    logger.log("Сервер остановлен администратором");
    ui->startServerButton->setEnabled(true);
    ui->stopServerButton->setEnabled(false);
}

void ServerMainWindow::clearLogs()
{
    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "Подтверждение",
        "Вы уверены, что хотите очистить логи?",
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        // Очистка логов
        QFile logFile("logs/chat_log.txt");
        if (logFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            logFile.close();
            logger.log("Логи очищены администратором");
            ui->messageLog->clear();
        }
    }
}

void ServerMainWindow::on_userListView_clicked(const QModelIndex& index)
{
    // Обработка клика по пользователю
    // Здесь можно добавить дополнительную логику
}

void ServerMainWindow::on_startServerButton_clicked()
{
    startServer();
}

void ServerMainWindow::on_stopServerButton_clicked()
{
    stopServer();
}

void ServerMainWindow::on_clearLogsButton_clicked()
{
    clearLogs();
}

void ServerMainWindow::banUser()
{
    // Реализация бана пользователя
    logger.log("Пользователь забанен администратором");
}

void ServerMainWindow::unbanUser()
{
    // Реализация разбана пользователя
    logger.log("Бан пользователя снят администратором");
}

void ServerMainWindow::kickUser()
{
    // Реализация отключения пользователя
    logger.log("Пользователь отключен администратором");
}
