#include "ChatManager.h"
#include <QDebug>
#include <QDateTime>
#include <QCoreApplication>

ChatManager::ChatManager(QObject* parent) : QObject(parent), isConnected(false) {
    // Инициализация компонентов
    logger = nullptr;
    network = nullptr;
    security = nullptr;
    mainWindow = nullptr;
}

ChatManager::~ChatManager() {
    disconnectFromServer();
}

void ChatManager::setLogger(Logger* log) {
    logger = log;
}

void ChatManager::setNetwork(NetworkManager* net) {
    network = net;
}

void ChatManager::setSecurity(SecurityManager* sec) {
    security = sec;
}

void ChatManager::setMainWindow(MainWindow* window) {
    mainWindow = window;
}

bool ChatManager::connectToServer(const QString& username, const QString& password) {
    if (!security || !network) {
        logger->log("Не настроены компоненты безопасности или сети");
        return false;
    }

    if (!security->authenticateUser(username, password)) {
        logger->log("Ошибка аутентификации пользователя");
        emit connectionStatusChanged(false);
        return false;
    }

    currentUser = username;
    isConnected = network->init();

    if (isConnected) {
        logger->log("Успешное подключение пользователя " + username);
        emit connectionStatusChanged(true);
        updateUserList();
        return true;
    }

    logger->log("Ошибка подключения к серверу");
    emit connectionStatusChanged(false);
    return false;
}

void ChatManager::disconnectFromServer() {
    if (isConnected) {
        network->stop();
        isConnected = false;
        connectedUsers.clear();
        emit connectionStatusChanged(false);
        logger->log("Отключение от сервера");
    }
}

bool ChatManager::sendMessage(const QString& recipient, const QString& message) {
    if (!isConnected) {
        logger->log("Невозможно отправить сообщение: не подключено к серверу");
        return false;
    }

    QString formattedMessage = QString("%1 -> %2: %3")
        .arg(currentUser)
        .arg(recipient)
        .arg(message);

    if (!network->sendMessage(formattedMessage)) {
        logger->log("Ошибка при отправке сообщения");
        return false;
    }

    // Сохраняем в историю
    {
        QMutexLocker locker(&chatMutex);
        messageHistory[currentUser].append(formattedMessage);
    }

    logger->log("Сообщение успешно отправлено");
    return true;
}

QStringList ChatManager::getMessageHistory() const {
    QMutexLocker locker(&chatMutex);
    QStringList history;
    for (const auto& messages : messageHistory.values()) {
        history << messages;
    }
    return history;
}

void ChatManager::processIncomingMessage(const QString& message) {
    QMutexLocker locker(&chatMutex);

    // Парсим сообщение
    int separatorPos = message.indexOf(" -> ");
    if (separatorPos > 0) {
        QString sender = message.left(separatorPos);
        QString rest = message.mid(separatorPos + 4);
        int colonPos = rest.indexOf(':');
        if (colonPos > 0) {
            QString recipient = rest.left(colonPos);
            QString msgText = rest.mid(colonPos + 2);

            // Обновляем историю сообщений
            messageHistory[sender].append(message);

            // Проверяем, для текущего ли пользователя сообщение
            if (recipient == currentUser || recipient == "all") {
                emit newMessageReceived(message);
                logger->log("Получено новое сообщение: " + message);
            }
        }
    }
}

void ChatManager::updateUserList() {
    QMutexLocker locker(&chatMutex);
    connectedUsers = network->getConnectedUsers();
    emit userListUpdated(connectedUsers);
}

QStringList ChatManager::getConnectedUsers() const {
    QMutexLocker locker(&chatMutex);
    return connectedUsers;
}

bool ChatManager::isUserConnected(const QString& username) const {
    QMutexLocker locker(&chatMutex);
    return connectedUsers.contains(username);
}

void ChatManager::clearMessageHistory() {
    QMutexLocker locker(&chatMutex);
    messageHistory.clear();
    logger->log("История сообщений очищена");
}

void ChatManager::saveMessageHistory(const QString& filename) const {
    QMutexLocker locker(&chatMutex);
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        logger->log("Ошибка сохранения истории сообщений");
        return;
    }

    QTextStream out(&file);
    for (const auto& messages : messageHistory) {
        for (const auto& message : messages) {
            out << message << "\n";
        }
    }
    file.close();
}

void ChatManager::loadMessageHistory(const QString& filename) {
    QMutexLocker locker(&chatMutex);
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        logger->log("Ошибка загрузки истории сообщений");
        return;
    }

    QTextStream in(&file);
    QString line;
    while (!in.atEnd()) {
        line = in.readLine();
        if (!line.isEmpty()) {
            // Парсим и добавляем в историю
            int separatorPos = line.indexOf(" -> ");
            if (separatorPos > 0) {
                QString sender = line.left(separatorPos);
                messageHistory[sender].append(line);
            }
        }
    }
    file.close();
}

void ChatManager::broadcastMessage(const QString& message) {
    if (isConnected) {
        network->broadcastMessage(message);
        logger->log("Широковещательное сообщение отправлено");
    }
}

void ChatManager::handlePrivateMessage(const QString& sender, const QString& recipient, const QString& message) {
    QString formattedMessage = QString("%1 -> %2: %3")
        .arg(sender)
        .arg(recipient)
        .arg(message);

    if (isConnected) {
        network->sendMessage(formattedMessage);
        logger->log("Приватное сообщение отправлено");
    }
}

void ChatManager::updateUserStatus(const QString& username, const QString& status) {
    QMutexLocker locker(&chatMutex);
    // Логика обновления статуса пользователя
    logger->log("Обновлен статус пользователя " + username);
}

void ChatManager::handleUserDisconnection(const QString& username) {
    QMutexLocker locker(&chatMutex);
    connectedUsers.removeAll(username);
    emit userListUpdated(connectedUsers);
    logger->log("Пользователь " + username + " отключился");
}
