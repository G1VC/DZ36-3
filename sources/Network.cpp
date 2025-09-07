#include "Network.h"
#include <iostream>
#include <string>
#include <thread>
#include <vector>
#include <mutex>
#include <queue>
#include <WS2tcpip.h>
#include "Logger.h"

// Конструктор
NetworkManager::NetworkManager(Logger* log) : logger(log) {
    isRunning = false;
    incomingMessages = std::queue<std::string>();
    clients = std::vector<Client>();
}

// Деструктор
NetworkManager::~NetworkManager() {
    stop();
    WSACleanup();
}

// Инициализация сетевого соединения
void NetworkManager::init() {
    if (!isRunning) {
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            logger->log("Ошибка инициализации Winsock");
            return;
        }

        isRunning = true;
        networkThread = std::thread(&NetworkManager::startListening, this);
        networkThread.detach();
    }
}

// Остановка сетевого соединения
void NetworkManager::stop() {
    isRunning = false;

    if (listenSocket != INVALID_SOCKET) {
        closesocket(listenSocket);
        listenSocket = INVALID_SOCKET;
    }

    // Закрываем все клиентские подключения
    for (auto& client : clients) {
        if (client.socket != INVALID_SOCKET) {
            closesocket(client.socket);
        }
    }
    clients.clear();
}

// Отправка сообщения
bool NetworkManager::sendMessage(const std::string& message) {
    std::lock_guard<std::mutex> lock(mtx);

    for (auto& client : clients) {
        if (client.socket != INVALID_SOCKET) {
            if (send(client.socket, message.c_str(), message.length(), 0) == SOCKET_ERROR) {
                logger->log("Ошибка отправки сообщения клиенту");
                return false;
            }
        }
    }
    return true;
}

// Получение сообщения
std::string NetworkManager::receiveMessage() {
    std::lock_guard<std::mutex> lock(mtx);

    if (!incomingMessages.empty()) {
        std::string message = incomingMessages.front();
        incomingMessages.pop();
        return message;
    }
    return "";
}

// Получение списка подключенных пользователей
std::vector<std::string> NetworkManager::getConnectedUsers() {
    std::vector<std::string> userList;

    for (const auto& client : clients) {
        if (!client.username.empty()) {
            userList.push_back(client.username);
        }
    }
    return userList;
}

// Обработка входящих сообщений
void NetworkManager::processIncomingMessages() {
    std::string message;

    while (isRunning) {
        message = receiveMessage();
        if (!message.empty()) {
            // Здесь можно добавить обработку сообщений
            logger->log("Обработано входящее сообщение: " + message);
        }
    }
}

// Функция для широковещательной рассылки
void NetworkManager::broadcastMessage(const std::string& message, SOCKET excludeSocket) {
    std::lock_guard<std::mutex> lock(mtx);

    for (auto& client : clients) {
        if (client.socket != excludeSocket) {
            if (send(client.socket, message.c_str(), message.length(), 0) == SOCKET_ERROR) {
                logger->log("Ошибка широковещательной рассылки");
            }
        }
    }
}

// Обработка клиентского подключения
void NetworkManager::handleClient(SOCKET clientSocket) {
    char buffer[1024];
    int bytesReceived;

    while (isRunning) {
        bytesReceived = recv(clientSocket, buffer, 1024, 0);

        if (bytesReceived > 0) {
            std::string message(buffer, bytesReceived);
            logger->log("Получено сообщение от клиента: " + message);

            // Добавляем сообщение в очередь
            std::lock_guard<std::mutex> lock(mtx);
            //
            incomingMessages.push(message);
        }
        else if (bytesReceived == 0) {
            // Клиент отключился
            logger->log("Клиент отключился");
            removeClient(clientSocket);
            closesocket(clientSocket);
            break;
        }
        else {
            // Ошибка при получении данных
            logger->log("Ошибка при получении данных от клиента");
            removeClient(clientSocket);
            closesocket(clientSocket);
            break;
        }
    }
}

// Удаление клиента из списка
void NetworkManager::removeClient(SOCKET clientSocket) {
    std::lock_guard<std::mutex> lock(mtx);

    for (auto it = clients.begin(); it != clients.end(); ++it) {
        if (it->socket == clientSocket) {
            logger->log("Удаление клиента " + it->username);
            clients.erase(it);
            break;
        }
    }
}

// Обработка подключения нового клиента
void NetworkManager::startListening() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        logger->log("Ошибка инициализации Winsock");
        return;
    }

    // Создание сокета для прослушивания
    listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCKET) {
        logger->log("Ошибка создания сокета");
        WSACleanup();
        return;
    }

    // Настройка параметров сокета
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = inet_addr(IP_ADDRESS.c_str());
    serverAddr.sin_port = htons(PORT);

    // Привязка сокета
    if (bind(listenSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        logger->log("Ошибка привязки сокета");
        closesocket(listenSocket);
        WSACleanup();
        return;
    }

    // Начало прослушивания
    if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) {
        logger->log("Ошибка начала прослушивания");
        closesocket(listenSocket);
        WSACleanup();
        return;
    }

    logger->log("Сервер запущен на порту " + std::to_string(PORT));

    while (isRunning) {
        SOCKET clientSocket = accept(listenSocket, nullptr, nullptr);
        if (clientSocket != INVALID_SOCKET) {
            logger->log("Новое подключение от клиента");

            // Создаем нового клиента
            Client newClient = { clientSocket, "" };
            clients.push_back(newClient);

            // Запускаем обработку клиента в отдельном потоке
            std::thread clientHandler(&NetworkManager::handleClient, this, clientSocket).detach();
        }
    }
}

// Функция для широковещательной рассылки
void NetworkManager::broadcastMessage(const std::string& message, SOCKET excludeSocket) {
    std::lock_guard<std::mutex> lock(mtx);

    for (auto& client : clients) {
        if (client.socket != excludeSocket) {
            if (send(client.socket, message.c_str(), message.length(), 0) == SOCKET_ERROR) {
                logger->log("Ошибка широковещательной рассылки");
            }
        }
    }
}
