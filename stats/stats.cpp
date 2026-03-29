
#include <iostream>
#include <vector>
#include <memory>
#include <fcntl.h>
#include <unistd.h>
#include "common.hpp"

class StatsApp {
private:
    std::string req_fifo_path;
    std::string resp_fifo_path;
    int req_fd;
    int resp_fd;

public:
    StatsApp(const std::string& req_fifo = "/tmp/server_req_fifo",
                const std::string& resp_fifo = "/tmp/server_resp_fifo")
        : req_fifo_path(req_fifo), resp_fifo_path(resp_fifo), req_fd(-1), resp_fd(-1) {
        connect();
    }
    
    ~StatsApp() {
        if (req_fd != -1) close(req_fd);
        if (resp_fd != -1) close(resp_fd);
    }
    
    void displayStats() {
        sendRequest();
        receiveAndDisplayStats();
    }
    
private:
    void connect() {
        req_fd = open(req_fifo_path.c_str(), O_WRONLY);
        if (req_fd == -1) {
            throw std::runtime_error("Не удалось открыть FIFO для запросов: " + req_fifo_path);
        }
        
        resp_fd = open(resp_fifo_path.c_str(), O_RDONLY);
        if (resp_fd == -1) {
            close(req_fd);
            throw std::runtime_error("Не удалось открыть FIFO для получения ответа: " + resp_fifo_path);
        }
    }
    
    void sendRequest() {
        char cmd = 's';
        if (write(req_fd, &cmd, 1) != 1) {
            throw std::runtime_error("Не удалось отправить запрос на сервер");
        }
    }
    
    void receiveAndDisplayStats() {
        int files_count = 0;
        int hash_count = 0;
        
        if (read(resp_fd, &files_count, sizeof(int)) != sizeof(int)) {
            throw std::runtime_error("Не удалось считать общее кол-во обработанных файлов");
        }
        
        if (read(resp_fd, &hash_count, sizeof(int)) != sizeof(int)) {
            throw std::runtime_error("Не удалось считать общее кол-во вредоносных хэшей");
        }
        
        std::cout << "Всего файлов обработано: " << files_count << "\n";
        std::cout << "Вредоносные файлы и их количество:\n";
        
        std::vector<HashCounter> hashes(hash_count);
        for (int i = 0; i < hash_count; ++i) {
            if (read(resp_fd, &hashes[i], sizeof(HashCounter)) != sizeof(HashCounter)) {
                throw std::runtime_error("Не удалось считать вредоносный хэш");
            }
            std::cout << "  " << hashes[i].hash << " -> " << hashes[i].count << "\n";
        }
        
        if (hash_count == 0) {
            std::cout << "  Не было обнаружено вредоносных хэшей\n";
        }
    }
};

int main() {
    try {
        StatsApp stats;
        stats.displayStats();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << '\n';
        return 1;
    }
}