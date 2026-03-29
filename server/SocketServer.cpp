
#include "SocketServer.hpp"
#include <arpa/inet.h>
#include <cstring>

SocketServer::SocketServer(int port_num) : port(port_num), running(false) {
    createSocket();
    bindSocket();
}

SocketServer::~SocketServer() {
    stop();
}

void SocketServer::createSocket() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        throw SocketException("Не удалось создать сокет");
    }
    
    // Устанавливаем опцию SO_REUSEADDR
    int opt = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        NetworkUtils::closeSocket(sock);
        throw SocketException("Failed to set socket options");
    }
    
    listen_socket.reset(sock);
}

void SocketServer::bindSocket() {
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    
    if (bind(listen_socket.get(), reinterpret_cast<sockaddr*>(&address), 
             sizeof(address)) == -1) {
        throw SocketException("Не удалось привязать сокет к порту " + std::to_string(port));
    }
}

void SocketServer::startListening(int backlog) {
    if (listen(listen_socket.get(), backlog) == -1) {
        throw SocketException("Не удалось начать прослушивание клиентов");
    }
    running = true;
}

void SocketServer::start() {
    startListening();
    std::cout << "Сервер запущен на порту " << port << "\n";
    std::cout << "Ожидание подключений...\n";
}

int SocketServer::acceptClient() {
    sockaddr_in client_address;
    socklen_t client_addr_len = sizeof(client_address);
    
    int client_socket = accept(listen_socket.get(), 
                               reinterpret_cast<sockaddr*>(&client_address),
                               &client_addr_len);
    
    if (client_socket == -1) {
        if (running) {
            throw SocketException("Не удалось подключить клиента к серверу");
        }
        return -1;
    }
    
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_address.sin_addr, client_ip, INET_ADDRSTRLEN);
    std::cout << "Клиент подключён: " << client_ip << ":" 
              << ntohs(client_address.sin_port) << '\n';
    
    return client_socket;
}

void SocketServer::stop() {
    running = false;
    listen_socket.reset();
}