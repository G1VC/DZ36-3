#pragma once

#include <QString>
#include <QByteArray>
#include <QStringList>
#include <QDebug>
#include <QCryptographicHash>
#include <vector>
#include <mutex>
#include "Logger.h"

class SecurityManager {
private:
    Logger* logger;
    std::mutex mtx;
    std::vector<std::string> registeredUsers;

    // Хеширование пароля
    QString hashPassword(const QString& password) const;

    // Проверка пароля
    bool verifyPassword(const QString& storedHash, const QString& providedPassword) const;

public:
    SecurityManager(Logger* log);
    ~SecurityManager();

    // Регистрация нового пользователя
    bool registerUser(const QString& username, const QString& password);

    // Аутентификация пользователя
    bool authenticateUser(const QString& username, const QString& password);

    // Проверка существования пользователя
    bool userExists(const QString& username) const;

    // Получение списка зарегистрированных пользователей
    std::vector<std::string> getRegisteredUsers() const;

    // Сброс паролей (для отладки)
    void resetPasswords();

    // Валидация имени пользователя
    bool isValidUsername(const QString& username) const;
};

// Реализация методов

QString SecurityManager::hashPassword(const QString& password) const {
    QByteArray salt = QCryptographicHash::hash(QByteArray("salt"), QCryptographicHash::Sha256);
    QByteArray hash = QCryptographicHash::hash(password.toUtf8() + salt, QCryptographicHash::Sha256);
    return hash.toHex();
}

bool SecurityManager::verifyPassword(const QString& storedHash, const QString& providedPassword) const {
    return storedHash == hashPassword(providedPassword);
}

SecurityManager::SecurityManager(Logger* log) : logger(log) {
    registeredUsers = std::vector<std::string>();
}

SecurityManager::~SecurityManager() {
    // Очистка данных
    registeredUsers.clear();
}

bool SecurityManager::registerUser(const QString& username, const QString& password) {
    std::lock_guard<std::mutex> lock(mtx);

    if (!isValidUsername(username)) {
        logger->log("Неверное имя пользователя при регистрации");
        return false;
    }

    if (userExists(username)) {
        logger->log("Пользователь уже существует");
        return false;
    }

    QString hashedPassword = hashPassword(password);
    registeredUsers.push_back(username.toStdString() + ":" + hashedPassword.toStdString());

    logger->log("Пользователь успешно зарегистрирован");
    return true;
}

bool SecurityManager::authenticateUser(const QString& username, const QString& password) {
    std::lock_guard<std::mutex> lock(mtx);

    for (const auto& user : registeredUsers) {
        QStringList parts = QString::fromStdString(user).split(':');
        if (parts.size() == 2 && parts[0] == username) {
            return verifyPassword(parts[1], password);
        }
    }

    logger->log("Ошибка аутентификации");
    return false;
}

bool SecurityManager::userExists(const QString& username) const {
    std::lock_guard<std::mutex> lock(mtx);

    for (const auto& user : registeredUsers) {
        QStringList parts = QString::fromStdString(user).split(':');
        if (parts.size() == 2 && parts[0] == username) {
            return true;
        }
    }
    return false;
}

std::vector<std::string> SecurityManager::getRegisteredUsers() const {
    std::lock_guard<std::mutex> lock(mtx);
    return registeredUsers;
}

bool SecurityManager::isValidUsername(const QString& username) const {
    // Простая валидация: длина 3-20 символов, только буквы и цифры
    return username.size() >= 3 && username.size() <= 20 &&
        username.matches(QRegularExpression("[a-zA-Z0-9]+"));
}
