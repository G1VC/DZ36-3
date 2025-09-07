#pragma once

#define APP_VERSION "5.0.0"

// Настройки подключения
#define SERVER_ADDRESS "chat.server.com"
#define SERVER_PORT 9999

// Протоколы
#define PROTOCOL_VERSION "1.0"
#define ENCRYPTION_ENABLED true

// Форматы данных
#define MESSAGE_MAX_LENGTH 4096
#define USERNAME_MAX_LENGTH 32
#define PASSWORD_MIN_LENGTH 6

// Временные интервалы
#define HEARTBEAT_INTERVAL 30000    // 30 секунд
#define AUTO_SAVE_INTERVAL 60000    // 60 секунд
#define MESSAGE_TIMEOUT 120000      // 2 минуты

// Режимы работы
enum class AppMode {
    NORMAL,
    DEBUG,
    TEST
};

// Константы для логгирования
#define LOG_LEVEL_DEBUG 1
#define LOG_LEVEL_INFO 2
#define LOG_LEVEL_WARNING 3
#define LOG_LEVEL_ERROR 4

// Пути к файлам
#define CONFIG_FILE "config.ini"
#define LOG_FILE "chat.log"
#define DATA_DIR "data/"
#define TEMP_DIR "temp/"

// Системные настройки
#define USE_SYSTEM_TRAY true
#define AUTO_START false
#define NOTIFICATIONS_ENABLED true

// Безопасность
#define SECURE_CONNECTION true
#define SSL_CERT_FILE "cert.pem"
#define SSL_KEY_FILE "privkey.pem"

// Интерфейс
#define DEFAULT_FONT "Arial"
#define DEFAULT_FONT_SIZE 12
#define THEME_LIGHT "light"
#define THEME_DARK "dark"
#define DEFAULT_THEME THEME_LIGHT

// Ограничения
#define MAX_CONTACTS 1000
#define MAX_GROUPS 100
#define MAX_ATTACHMENTS 5

// Системные сообщения
#define WELCOME_MESSAGE "Добро пожаловать в чат!"
#define GOODBYE_MESSAGE "До свидания!"
#define ERROR_MESSAGE "Произошла ошибка"

// Настройки автосохранения
#define AUTO_SAVE_HISTORY true
#define AUTO_SAVE_SETTINGS true
#define AUTO_SAVE_CONTACTS true

// Отладка
#ifdef _DEBUG
#define DEBUG_MODE true
#else
#define DEBUG_MODE false
#endif

// Макросы для отладки
#ifdef DEBUG_MODE
#define LOG_DEBUG(msg) qDebug() << msg
#else
#define LOG_DEBUG(msg)
#endif

// Настройки API
#define API_KEY "your_api_key_here"
#define API_VERSION "2.0"
#define API_ENDPOINT "https://api.chat.com"

// Настройки уведомлений
#define NOTIFICATION_SOUND "notification.mp3"
#define NOTIFICATION_ICON "icon.png"

