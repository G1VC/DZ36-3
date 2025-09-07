#pragma once

#include <WS2tcpip.h>
#include <string>
#include <vector>
#include <mutex>
#include <thread>
#include <queue>
#include "Logger.h"

class NetworkManager {
private:
    WSADATA wsaData;
    SOCKET listenSocket;
    std::thread networkThread;
    std::mutex mtx;
    std::queue<std::string> incomingMessages;
    bool isRunning;
    Logger* logger;

    // Настройки подключения
    const int PORT = 5000;
    const std::string IP_ADDRESS = "127.0.0.1";

    // Структура для хранения подключений
    struct Client {
        SOCKET socket;
        std::string username;
    };
    std::vector<Client> clients;

    // Функция для обработки подключений
    void startListening();
    void handleClient(SOCKET clientSocket);
    void broadcastMessage(const std::string& message, SOCKET excludeSocket = INVALID_SOCKET);

public:
    NetworkManager(Logger* log);
    ~NetworkManager();

    // Методы управления сетью
    void init();
    void stop();
    bool sendMessage(const std::string& message);
    std::string receiveMessage();

    // Получение списка подключенных клиентов
    std::vector<std::string> getConnectedUsers();

    // Обработка входящих сообщений
    void processIncomingMessages();
};

// Прототипы методов

void NetworkManager::startListening() {
    // Инициализация Winsock
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    // Создание сокета
    listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCKET) {
        logger->log("Ошибка создания сокета");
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
        return;
    }

    // Начало прослушивания
    listen(listenSocket, SOMAXCONN);
    logger->log("Сервер запущен на порту " + std::to_string(PORT));

    while (isRunning) {
        SOCKET clientSocket = accept(listenSocket, nullptr, nullptr);
        if (clientSocket != INVALID_SOCKET) {
            logger->log("Новое подключение от клиента");
            clients.push_back({ clientSocket, "" });
            std::thread(&NetworkManager::handleClient, this, clientSocket).detach();
        }
    }
}

void NetworkManager::handleClient(SOCKET clientSocket) {
    char buffer[1024];
    int bytesReceived;

    while (isRunning) {
        bytesReceived = recv(clientSocket, buffer, 1024, 0);
        if (bytesReceived > 0) {
            std::string message(buffer, bytesReceived);
            logger->log("Получено сообщение: " + message);
            incomingMessages.push(message);
        }
        else {
            // Обработка отключения клиента
            logger->log("Клиент отключился");
            closesocket(clientSocket);
            break;
        }
    }
}

bool NetworkManager::sendMessage(const std::string& message) {
    std::lock_guard<std::mutex> lock(mtx);
    for (auto& client : clients) {
        if (send(client.socket, message.c_str(), message.length(), 0) == SOCKET_ERROR) {
            logger->log("Ошибка отправки сообщения");
            return false;
        }
    }
    return true;
}
