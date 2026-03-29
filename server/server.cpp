
#include <iostream>
#include <signal.h>
#include <sys/wait.h>
#include <memory>
#include <filesystem>
#include <boost/program_options.hpp>
#include "common.hpp"
#include "HashManager.hpp"
#include "SocketServer.hpp"
#include "StatsManager.hpp"

namespace fs = std::filesystem;
namespace po = boost::program_options;

class ServerApplication {
private:
    std::unique_ptr<SocketServer> server;
    std::unique_ptr<HashManager> hash_manager;
    std::unique_ptr<StatsManager> stats_manager;
    
    int port;
    std::string config_path;
    
    static constexpr const char* REQ_FIFO = "/tmp/server_req_fifo";
    static constexpr const char* RESP_FIFO = "/tmp/server_resp_fifo";

public:
    ServerApplication(int argc, char* argv[]) {
        parseArguments(argc, argv);
    }
    
    void run() {
        validateFile();

        // Инициализация компонентов
        hash_manager = std::make_unique<HashManager>(config_path);
        hash_manager->loadHashes();
        
        stats_manager = std::make_unique<StatsManager>(REQ_FIFO, RESP_FIFO);
        stats_manager->initSharedMemory();
        stats_manager->startFifoProcess();
        
        server = std::make_unique<SocketServer>(port);
        server->start();
        
        setupSignalHandlers();
        
        // Основной цикл обработки клиентов
        while (server->isRunning()) {
            try {
                int client_socket = server->acceptClient();
                if (client_socket == -1) continue;
                
                handleClient(client_socket);
                
            } catch (const std::exception& e) {
                std::cerr << "Ошибка: " << e.what() << '\n';
            }
        }
    }
    
private:
    void parseArguments(int argc, char* argv[]) {

        po::options_description desc("Разрешённые опции");
        desc.add_options()
            ("help,h", "Вывод вспомогательного сообщения")
            ("port,p", po::value<int>(&port)->required(), "Порт сокета")
            ("config,c", po::value<std::string>(&config_path)->required(), "Путь к конфигурационному файлу");
    
        po::variables_map vm;
        po::store(po::parse_command_line(argc, argv, desc), vm);

        if (vm.count("help")) {
            std::cout << desc << '\n';
            exit(0);
        }

        po::notify(vm);
    }

    void validateFile() {
        if (port < MIN_PORT || port > MAX_PORT) {
            throw SocketException("Невалидный порт: " + std::to_string(port));
        }
        
        if (!fs::exists(config_path)) {
            throw FileException("Файл не существует: " + config_path);
        }
        
        if (!fs::is_regular_file(config_path)) {
            throw FileException("Не является файлом: " + config_path);
        }
    }
    
    void setupSignalHandlers() {
        signal(SIGCHLD, [](int) {
            while (waitpid(-1, nullptr, WNOHANG) > 0);
        });
        
        signal(SIGINT, [](int) {
            StatsManager::cleanupFifos(REQ_FIFO, RESP_FIFO);
            exit(0);
        });
    }
    
    void handleClient(int client_socket) {
        pid_t pid = fork();
        
        if (pid < 0) {
            throw std::runtime_error("Не удалось создать дочерний процесс");
        }
        
        if (pid == 0) {
            try {
                size_t file_size;
                if (!NetworkUtils::recvAll(client_socket, &file_size, sizeof(file_size))) {
                    throw SocketException("Не удалось получить размер файла");
                }
                
                std::string hash = HashManager::computeMD5(client_socket, file_size);
                
                char result = hash_manager->isMalicious(hash);
                
                if (!NetworkUtils::sendAll(client_socket, &result, 1)) {
                    throw SocketException("Не удалось отправить результат");
                }
                
                if (result == 'y') {
                    stats_manager->updateHashCount(hash);
                }
                
                stats_manager->updateClientCount();
                
                std::cout << "Клиент обработан (PID: " << getpid() 
                          << ", хэш: " << hash << ")\n";
                          
            } catch (const std::exception& e) {
                std::cerr << "Ошибка в дочернем процессе: " << e.what() << '\n';
            }
            
            NetworkUtils::closeSocket(client_socket);
            exit(0);
        } else {
            NetworkUtils::closeSocket(client_socket);
        }
    }
};

int main(int argc, char* argv[]) {
    try {
        ServerApplication app(argc, argv);
        app.run();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << '\n';
        return 1;
    }
}