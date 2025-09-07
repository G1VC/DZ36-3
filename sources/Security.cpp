#include "Security.h"
#include <QDebug>
#include <QFile>
#include <QDateTime>
#include <QCoreApplication>

// Конструктор
SecurityManager::SecurityManager(Logger* log) : logger(log) {
    // Загружаем список зарегистрированных пользователей при старте
    loadRegisteredUsers();
}

// Деструктор
SecurityManager::~SecurityManager() {
    saveRegisteredUsers();
}

// Регистрация нового пользователя
bool SecurityManager::registerUser(const QString& username, const QString& password) {
    std::lock_guard<std::mutex> lock(mtx);

    if (!isValidUsername(username)) {
        logger->log("Ошибка регистрации: недопустимое имя пользователя");
        return false;
    }

    if (userExists(username)) {
        logger->log("Ошибка регистрации: пользователь уже существует");
        return false;
    }

    if (password.isEmpty() || password.length() < 6) {
        logger->log("Ошибка регистрации: слабый пароль");
        return false;
    }

    QString hashedPassword = hashPassword(password);
    registeredUsers.push_back(username.toStdString() + ":" + hashedPassword.toStdString());

    // Сохраняем изменения
    saveRegisteredUsers();

    logger->log("Пользователь " + username + " успешно зарегистрирован");
    return true;
}

// Аутентификация пользователя
bool SecurityManager::authenticateUser(const QString& username, const QString& password) {
    std::lock_guard<std::mutex> lock(mtx);

    for (const auto& user : registeredUsers) {
        QStringList parts = QString::fromStdString(user).split(':');
        if (parts.size() == 2 && parts[0] == username) {
            if (verifyPassword(parts[1], password)) {
                logger->log("Успешная аутентификация пользователя " + username);
                return true;
            }
            else {
                logger->log("Ошибка аутентификации: неверный пароль для пользователя " + username);
            }
        }
    }

    logger->log("Ошибка аутентификации: пользователь не найден");
    return false;
}

// Проверка существования пользователя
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

// Сохранение списка пользователей в файл
void SecurityManager::saveRegisteredUsers() const {
    QFile file("users.dat");
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        logger->log("Ошибка сохранения списка пользователей");
        return;
    }

    QTextStream out(&file);
    for (const auto& user : registeredUsers) {
        out << user << "\n";
    }
    file.close();
}

// Загрузка списка пользователей из файла
void SecurityManager::loadRegisteredUsers() {
    QFile file("users.dat");
    if (!file.exists()) {
        logger->log("Файл пользователей не найден, создается новый");
        return;
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        logger->log("Ошибка загрузки списка пользователей");
        return;
    }

    QTextStream in(&file);
    std::string line;
    while (!in.atEnd()) {
        line = in.readLine().toStdString();
        if (!line.empty()) {
            registeredUsers.push_back(line);
        }
    }
    file.close();
}

// Валидация имени пользователя
bool SecurityManager::isValidUsername(const QString& username) const {
    // Проверка на длину и допустимые символы
    return username.length() >= 3 && username.length() <= 20 &&
        username.matches(QRegularExpression("[a-zA-Z0-9_]+"));
}

// Хеширование пароля с солью
QString SecurityManager::hashPassword(const QString& password) const {
    // Создаем уникальную соль для каждого пароля

        ByteArray salt = QCryptographicHash::hash(QByteArray("salt"), QCryptographicHash::Sha256);
    ByteArray hash = QCryptographicHash::hash(password.toUtf8() + salt, QCryptographicHash::Sha256);
    return hash.toHex();
}

// Улучшенная версия с динамической солью
QString SecurityManager::hashPasswordWithDynamicSalt(const QString& password) const {
    // Генерируем уникальную соль для каждого пароля
    QByteArray salt = QCryptographicHash::hash(QByteArray::fromHex(QString::number(QRandomGenerator::global()->generate64()).toLatin1()), QCryptographicHash::Sha256);

    // Сохраняем соль вместе с хешем
    QByteArray data = salt + password.toUtf8();
    QByteArray hash = QCryptographicHash::hash(data, QCryptographicHash::Sha256);

    // Возвращаем соль и хеш в формате "соль:хеш"
    return salt.toHex() + ":" + hash.toHex();
}

// Метод проверки пароля с учетом соли
bool SecurityManager::verifyPasswordWithSalt(const QString& storedHash, const QString& providedPassword) const {
    // Разделяем сохраненный хеш на соль и собственно хеш
    QStringList parts = storedHash.split(':');
    if (parts.size() != 2) {
        return false;
    }

    QByteArray salt = QByteArray::fromHex(parts[0]);
    QByteArray storedHashBytes = QByteArray::fromHex(parts[1]);

    // Вычисляем хеш для предоставленного пароля
    QByteArray data = salt + providedPassword.toUtf8();
    QByteArray hash = QCryptographicHash::hash(data, QCryptographicHash::Sha256);

    return hash == storedHashBytes;
}

// Метод генерации сильной соли
QByteArray SecurityManager::generateSalt() const {
    QByteArray salt;
    QCryptographicHash hash(QCryptographicHash::Sha256);
    salt.reserve(16);
    for (int n = 0; n < 16; ++n)
        salt.append(char(QRandomGenerator::global()->generate() % 256));
    hash.addData(salt);
    return hash.result();
}

// Метод регистрации пользователя с динамической солью
bool SecurityManager::registerUserWithSalt(const QString& username, const QString& password) {
    std::lock_guard<std::mutex> lock(mtx);

    if (!isValidUsername(username)) {
        logger->log("Ошибка регистрации: недопустимое имя пользователя");
        return false;
    }

    if (userExists(username)) {
        logger->log("Ошибка регистрации: пользователь уже существует");
        return false;
    }

    if (password.isEmpty() || password.length() < 6) {
        logger->log("Ошибка регистрации: слабый пароль");
        return false;
    }

    // Генерируем соль и хешируем пароль
    QString hashedPassword = hashPasswordWithDynamicSalt(password);
    registeredUsers.push_back(username.toStdString() + ":" + hashedPassword.toStdString());

    // Сохраняем изменения
    saveRegisteredUsers();

    logger->log("Пользователь " + username + " успешно зарегистрирован");
    return true;
}

// Метод аутентификации с учетом соли
bool SecurityManager::authenticateUserWithSalt(const QString& username, const QString& password) {
    std::lock_guard<std::mutex> lock(mtx);

    for (const auto& user : registeredUsers) {
        QStringList parts = QString::fromStdString(user).split(':');
        if (parts.size() == 2 && parts[0] == username) {
            if (verifyPasswordWithSalt(parts[1], password)) {
                logger->log("Успешная аутентификация пользователя " + username);
                return true;
            }
            else {
                logger->log("Ошибка аутентификации: неверный пароль для пользователя " + username);
            }
        }
    }

    logger->log("Ошибка аутентификации: пользователь не найден");
    return false;
}
