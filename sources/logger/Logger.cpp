#include "Logger.h"
#include <iostream>
#include <fstream>
#include <mutex>
#include <chrono>
#include <string>
#include <vector>

Logger::Logger() {
    // Открываем файл в режиме добавления с созданием, если не существует
    logFile.open("logs/chat_log.txt", std::ios::app | std::ios::in);
    if (!logFile.is_open()) {
        std::cerr << "Ошибка открытия файла логов\n";
    }
}

Logger::~Logger() {
    if (logFile.is_open()) {
        logFile.close();
    }
}

void Logger::log(const std::string& message, LogType type) {
    // Блокируем для записи
    std::unique_lock<std::shared_mutex> lock(mtx);

    // Добавляем временную метку
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);

    // Форматируем сообщение в зависимости от типа
    std::string prefix;
    switch (type) {
    case SYSTEM:
        prefix = "[СИСТЕМНОЕ] ";
        break;
    case CHAT:
        prefix = "[ЧАТ] ";
        break;
    case PRIVATE:
        prefix = "[ПРИВАТ] ";
        break;
    case MODERATION:
        prefix = "[МОДЕРАЦИЯ] ";
        break;
    default:
        prefix = "[ИНФОРМАЦИЯ] ";
    }

    logFile << "[" << std::ctime(&time) << "]"
        << prefix
        << message << "\n";
    logFile.flush();  // Гарантируем запись в файл
}

std::string Logger::readLine() {
    // Блокируем для чтения
    std::shared_lock<std::shared_mutex> lock(mtx);

    std::string line;
    if (std::getline(logFile, line)) {
        // Возвращаемся к началу файла после чтения
        logFile.seekg(0, std::ios::beg);
        return line;
    }
    return "";
}

void Logger::clearLogs() {
    std::unique_lock<std::shared_mutex> lock(mtx);
    logFile.clear();
    logFile.seekp(0);
    logFile.close();
    logFile.open("logs/chat_log.txt", std::ios::trunc);
}

std::vector<std::string> Logger::getLogHistory() {
    std::shared_lock<std::shared_mutex> lock(mtx);
    std::vector<std::string> logHistory;
    std::string line;

    logFile.seekg(0, std::ios::beg);
    while (std::getline(logFile, line)) {
        logHistory.push_back(line);
    }

    return logHistory;
}
