#pragma once

#include "common.hpp"
#include <netinet/in.h>

class SocketServer {
private:
    SocketGuard listen_socket;
    sockaddr_in address;
    int port;
    bool running;

public:
    explicit SocketServer(int port);
    ~SocketServer();
    
    void start();
    int acceptClient();
    void stop();
    bool isRunning() const { return running; }
    
private:
    void createSocket();
    void bindSocket();
    void startListening(int backlog = 10);
};