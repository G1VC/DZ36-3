#pragma once

#include <QObject>
#include <QVector>
#include <QMutex>
#include <QMap>
#include "Logger.h"
#include "NetworkManager.h"
#include "SecurityManager.h"
#include "MainWindow.h"

class ChatManager : public QObject {
    Q_OBJECT

private:
    Logger* logger;
    NetworkManager* network;
    SecurityManager* security;
    MainWindow* mainWindow;

    QMutex chatMutex;
    QMap<QString, QString> messageHistory;  // История сообщений
    QVector<QString> connectedUsers;        // Список подключенных пользователей

    QString currentUser;                   // Текущий авторизованный пользователь
    bool isConnected;                     // Статус подключения

public:
    explicit ChatManager(QObject* parent = nullptr);
    ~ChatManager();

    // Инициализация компонентов
    void setLogger(Logger* log);
    void setNetwork(NetworkManager* net);
    void setSecurity(SecurityManager* sec);
    void setMainWindow(MainWindow* window);

    // Управление подключением
    bool connectToServer(const QString& username, const QString& password);
    void disconnectFromServer();

    // Работа с сообщениями
    bool sendMessage(const QString& recipient, const QString& message);
    QStringList getMessageHistory() const;

    // Управление пользователями
    QStringList getConnectedUsers() const;
    bool isUserConnected(const QString& username) const;

public slots:
    void processIncomingMessage(const QString& message);
    void updateUserList();

signals:
    void newMessageReceived(const QString& message);
    void userListUpdated(const QStringList& users);
    void connectionStatusChanged(bool status);
};

// Реализация методов

bool ChatManager::connectToServer(const QString& username, const QString& password) {
    if (!security->authenticateUser(username, password)) {
        logger->log("Ошибка аутентификации пользователя");
        return false;
    }

    currentUser = username;
    isConnected = network->init();

    if (isConnected) {
        logger->log("Успешное подключение пользователя " + username);
        emit connectionStatusChanged(true);
    }

    return isConnected;
}

bool ChatManager::sendMessage(const QString& recipient, const QString& message) {
    if (!isConnected) return false;

    QString fullMessage = QString("%1: %2").arg(currentUser).arg(message);
    if (!network->sendMessage(fullMessage)) {
        logger->log("Ошибка отправки сообщения");
        return false;
    }

    messageHistory[recipient].append(fullMessage);
    logger->log("Отправлено сообщение пользователю " + recipient);
    return true;
}

void ChatManager::processIncomingMessage(const QString& message) {
    QMutexLocker locker(&chatMutex);

    // Парсим сообщение
    int colonPos = message.indexOf(':');
    if (colonPos > 0) {
        QString sender = message.left(colonPos);
        QString msgText = message.mid(colonPos + 1);

        // Обновляем историю сообщений
        messageHistory[sender].append(msgText);

        // Отправляем сигнал о новом сообщении
        emit newMessageReceived(message);

        logger->log("Получено сообщение от " + sender);
    }
}

QStringList ChatManager::getMessageHistory() const {
    QMutexLocker locker(&chatMutex);
    return messageHistory.values().join('\n').split('\n');
}

QStringList ChatManager::getConnectedUsers() const {
    QMutexLocker locker(&chatMutex);
    return connectedUsers;
}
