#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <semaphore.h>
#include <system_error>
#include <cstring>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <openssl/evp.h>

constexpr size_t BUFFER_SIZE = 4096;
constexpr int MIN_PORT = 1024;
constexpr int MAX_PORT = 65535;
constexpr size_t MAX_HASHES = 1024;
constexpr size_t HASH_SIZE = 33;

struct HashCounter {
    char hash[HASH_SIZE];
    int count;
};

struct SharedData {
    int client_count;
    int hash_count;
    HashCounter hashes[MAX_HASHES];
    sem_t counter_mutex;
    sem_t map_mutex;
};

class SocketException : public std::runtime_error {
public:
    explicit SocketException(const std::string& msg) 
        : std::runtime_error("Ошибка сокета: " + msg) {}
};

class FileException : public std::runtime_error {
public:
    explicit FileException(const std::string& msg) 
        : std::runtime_error("Ошибка файла: " + msg) {}
};

class CryptoException : public std::runtime_error {
public:
    explicit CryptoException(const std::string& msg) 
        : std::runtime_error("Ошибка хэширования: " + msg) {}
};


class NetworkUtils {
public:
    static bool sendAll(int sock, const void* data, size_t size) {
        size_t total = 0;
        while (total < size) {
            ssize_t sent = send(sock, static_cast<const char*>(data) + total, size - total, 0);
            if (sent <= 0) return false;
            
            total += sent;
        }
        return true;
    }

    static bool recvAll(int sock, void* buffer, size_t size) {
        size_t total = 0;
        while (total < size) {
            ssize_t bytes = recv(sock, static_cast<char*>(buffer) + total, size - total, 0);
            if (bytes <= 0) return false;

            total += bytes;
        }
        return true;
    }

    static void closeSocket(int& sock) {
        if (sock != -1) {
            close(sock);
            sock = -1;
        }
    }
};

class SocketGuard {
private:
    int sock;

public:
    SocketGuard() : sock(-1) {}
    explicit SocketGuard(int s) : sock(s) {}
    
    ~SocketGuard() {
        reset();
    }
    
    SocketGuard(const SocketGuard&) = delete;
    SocketGuard& operator=(const SocketGuard&) = delete;
    
    SocketGuard(SocketGuard&& other) noexcept : sock(other.sock) {
        other.sock = -1;
    }
    
    SocketGuard& operator=(SocketGuard&& other) noexcept {
        if (this != &other) {
            reset();
            sock = other.sock;
            other.sock = -1;
        }
        return *this;
    }
    
    int get() const { return sock; }
    
    void reset(int new_sock = -1) {
        if (sock != -1) {
            close(sock);
        }
        sock = new_sock;
    }
    
    explicit operator bool() const { return sock != -1; }
};