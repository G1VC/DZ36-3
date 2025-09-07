#pragma once

#include <fstream>
#include <mutex>
#include <string>
#include <vector>

// Типы логов
enum class LogType {
    SYSTEM,    // Системные сообщения
    CHAT,      // Сообщения чата
    PRIVATE,   // Приватные сообщения
    MODERATION // Действия модерации
};

class Logger {
private:
    std::fstream logFile;
    std::shared_mutex mtx;  // Мьютекс для потокобезопасности
    std::vector<std::string> logHistory;  // История логов

public:
    // Конструктор открывает файл в режиме добавления
    Logger();

    // Деструктор закрывает файл
    ~Logger();

    // Запись строки в лог с указанием типа
    void log(const std::string& message, LogType type);

    // Чтение одной строки из лога
    std::string readLine();

    // Очистка логов
    void clearLogs();

    // Получение истории логов
    std::vector<std::string> getLogHistory() const;

    // Сохранение истории логов в файл
    void saveLogHistory();

    // Загрузка истории логов из файла
    void loadLogHistory();
};
        