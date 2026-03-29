
#include <iostream>
#include <filesystem>
#include <fstream>
#include <memory>
#include <array>
#include <arpa/inet.h>
#include <boost/program_options.hpp>
#include "common.hpp"

namespace po = boost::program_options;
namespace fs = std::filesystem;

class ClientApplication {
private:
    int port;
    std::string file_path;
    SocketGuard client_socket;

public:
    ClientApplication(int argc, char* argv[]) {
        parseArguments(argc, argv);
    }
    
    void run() {
        validateFile();
        connectToServer();
        sendFile();
        receiveResponse();
    }
    
private:
    void parseArguments(int argc, char* argv[]) {
        po::options_description desc("Разешённые опции");
        desc.add_options()
            ("help,h", "Вывод вспомогательного сообщения")
            ("port,p", po::value<int>(&port)->required(), "Порт сокета")
            ("file,f", po::value<std::string>(&file_path)->required(), "Путь к файлу");
    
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
        
        if (!fs::exists(file_path)) {
            throw FileException("Файл не существует: " + file_path);
        }
        
        if (!fs::is_regular_file(file_path)) {
            throw FileException("Не является файлом: " + file_path);
        }
    }
    
    void connectToServer() {
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock == -1) {
            throw SocketException("Не удалось создать сокет");
        }
        
        client_socket.reset(sock);
        
        sockaddr_in server_address;
        server_address.sin_family = AF_INET;
        server_address.sin_port = htons(port);
        server_address.sin_addr.s_addr = inet_addr("127.0.0.1");
        
        if (connect(client_socket.get(), reinterpret_cast<sockaddr*>(&server_address), sizeof(server_address)) == -1) {
            throw SocketException("Не удалось подключиться к серверу");
        }
        
        std::cout << "Подключён к серверу по порту " << port << '\n';
    }
    
    void sendFile() {
        std::ifstream file(file_path, std::ios::binary);
        if (!file.is_open()) {
            throw FileException("Не удалось открыть файл: " + file_path);
        }
        
        size_t file_size = fs::file_size(file_path);
        
        if (!NetworkUtils::sendAll(client_socket.get(), &file_size, sizeof(file_size))) {
            throw SocketException("Не удалось отправить размер файла");
        }
        
        std::array<char, BUFFER_SIZE> buffer;
        
        while (file.read(buffer.data(), BUFFER_SIZE)) {
            size_t bytes_read = file.gcount();
            if (bytes_read > 0) {
                if (!NetworkUtils::sendAll(client_socket.get(), buffer.data(), bytes_read)) {
                    throw SocketException("Не удалось отправить данные файла на сервер");
                }
            }
        }
        
        // Отправляем последний кусок, если есть
        if (file.gcount() > 0) {
            if (!NetworkUtils::sendAll(client_socket.get(), buffer.data(), file.gcount())) {
                throw SocketException("Не удалось отправить последний кусок файла");
            }
        }
        
        std::cout << "Отправлен файл: " << file_path << " (" << file_size << " байт)\n";
    }
    
    void receiveResponse() {
        char result = 'n';
        
        if (!NetworkUtils::recvAll(client_socket.get(), &result, 1)) {
            throw SocketException("Не удалось получить ответ сервера");
        }
        
        std::cout << "Ответ сервера: Файл " << file_path;
        
        if (result == 'y') {
            std::cout << " - ВРЕДОНОСНЫЙ\n";
        } else {
            std::cout << " - БЕЗОПАСНЫЙ\n";
        }
    }
};

int main(int argc, char* argv[]) {
    try {
        ClientApplication app(argc, argv);
        app.run();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << '\n';
        return 1;
    }
}