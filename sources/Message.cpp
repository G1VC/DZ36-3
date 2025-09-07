#include "Message.h"
#include <QDebug>
#include <QDateTime>
#include <QRegularExpression>
#include <QCoreApplication>

// Конструкторы
Message::Message()
    : m_timestamp(QDateTime::currentDateTime())
    , m_isRead(false)
    , m_messageType(GroupMessage)
{
    m_messageId = QString::number(QRandomGenerator::global()->generate64());
}

Message::Message(const QString& messageId, User* sender, const QString& content,
    const QString& recipient, MessageType type)
    : m_messageId(messageId)
    , m_sender(sender)
    , m_timestamp(QDateTime::currentDateTime())
    , m_content(content)
    , m_recipient(recipient)
    , m_messageType(type)
    , m_isRead(false)
{
}

// Деструктор
Message::~Message() {
    delete m_sender;
}

// Проверка формата сообщения
bool Message::isValidContent() const {
    QRegularExpression regex("^[a-zA-Z0-9\\s!@#$%^&*()_+-=<>?{}[\\]]*$");
    return regex.match(m_content).hasMatch();
}

// Проверка на пустое содержание
bool Message::isEmpty() const {
    return m_content.isEmpty();
}

// Проверка времени жизни сообщения
bool Message::isExpired() const {
    QDateTime now = QDateTime::currentDateTime();
    return now.secsTo(m_timestamp) > 86400; // 1 день
}

// Форматирование времени
QString Message::getFormattedTimestamp() const {
    return m_timestamp.toString("dd.MM.yyyy HH:mm:ss");
}

// Проверка прав на редактирование
bool Message::canBeDeleted() const {
    QMutexLocker locker(&m_mutex);
    return !m_isRead && QDateTime::currentDateTime().secsTo(m_timestamp) < 300; // 5 минут
}

// Удаление сообщения
void Message::deleteMessage() {
    QMutexLocker locker(&m_mutex);
    if (canBeDeleted()) {
        m_content.clear();
        m_isRead = true;
        emit messageUpdated();
    }
}

// Проверка на системное сообщение
bool Message::isSystemMessage() const {
    return m_messageType == SystemMessage;
}

// Проверка на приватное сообщение
bool Message::isPrivateMessage() const {
    return m_messageType == PrivateMessage;
}

// Проверка на групповое сообщение
bool Message::isGroupMessage() const {
    return m_messageType == GroupMessage;
}

// Форматирование сообщения для вывода
QString Message::getFormattedMessage() const {
    QString formatted = m_sender->getUsername() + ": " + m_content;
    if (isPrivateMessage()) {
        formatted = "Приватное сообщение: " + formatted;
    }
    return formatted;
}

// Сериализация в JSON
QJsonObject Message::toJson() const {
    QMutexLocker locker(&m_mutex);
    QJsonObject json;
    json["id"] = m_messageId;
    json["sender"] = m_sender->getUsername();
    json["timestamp"] = m_timestamp.toString();
    json["content"] = m_content;
    json["isRead"] = m_isRead;
    json["recipient"] = m_recipient;
    json["type"] = static_cast<int>(m_messageType);
    return json;
}

// Десериализация из JSON
void Message::fromJson(const QJsonObject& json) {
    QMutexLocker locker(&m_mutex);
    m_messageId = json["id"].toString();
    m_content = json["content"].toString();
    m_recipient = json["recipient"].toString();

    // Восстановление отправителя
    User* sender = new User();
    sender->setUsername(json["sender"].toString());
    m_sender = sender;

    // Восстановление временной метки
    m_timestamp = QDateTime::fromString(
        json["timestamp"].toString(), Qt::ISODate);

    // Восстановление типа сообщения
    m_messageType = static_cast<MessageType>(json["type"].toInt());
    m_isRead = json["isRead"].toBool();

    // Проверка валидности восстановленного сообщения
    if (m_sender && m_sender->getUsername().isEmpty()) {
        delete m_sender;
        m_sender = nullptr;
        qDebug() << "Ошибка восстановления отправителя сообщения";
    }

    // Проверка содержания
    if (m_content.isEmpty()) {
        qDebug() << "Ошибка восстановления содержания сообщения";
    }
}

// Проверка возможности редактирования
bool Message::canBeEdited() const {
    QMutexLocker locker(&m_mutex);
    return !m_isRead && QDateTime::currentDateTime().secsTo(m_timestamp) < 300;
}

// Редактирование содержания
void Message::editContent(const QString& newContent) {
    QMutexLocker locker(&m_mutex);
    if (canBeEdited()) {
        m_content = newContent;
        updateTimestamp();
        emit messageUpdated();
    }
    else {
        qDebug() << "Невозможно отредактировать сообщение";
    }
}

// Форматирование сообщения для вывода
QString Message::getFormattedMessage() const {
    QMutexLocker locker(&m_mutex);
    QString formatted = m_sender->getUsername() + ": " + m_content;

    if (isPrivateMessage()) {
        formatted = "Приватное сообщение: " + formatted;
    }
    else if (isGroupMessage()) {
        formatted = "Групповое сообщение: " + formatted;
    }
    else if (isSystemMessage()) {
        formatted = "Системное сообщение: " + formatted;
    }

    return formatted;
}

// Проверка на пустое содержание
bool Message::isEmpty() const {
    QMutexLocker locker(&m_mutex);
    return m_content.isEmpty();
}

// Проверка формата содержания
bool Message::isValidContent() const {
    QRegularExpression regex("^[a-zA-Z0-9\\s!@#$%^&*()_+-=<>?{}\\*]*$");
    return regex.match(m_content).hasMatch();
}

// Получение времени в читаемом формате
QString Message::getReadableTimestamp() const {
    return m_timestamp.toString("dd.MM.yyyy HH:mm:ss");
}

// Проверка на устаревание
bool Message::isExpired() const {
    QDateTime now = QDateTime::currentDateTime();
    return now.secsTo(m_timestamp) > 86400; // 1 день
}

// Удаление сообщения
void Message::deleteMessage() {
    QMutexLocker locker(&m_mutex);
    if (canBeDeleted()) {
        m_content.clear();
        m_isRead = true;
        emit messageUpdated();
    }
}

// Проверка прав на удаление
bool Message::canBeDeleted() const {
    QMutexLocker locker(&m_mutex);
    return !m_isRead && QDateTime::currentDateTime().secsTo(m_timestamp) < 300; // 5 минут
}
