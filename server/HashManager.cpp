
#include "HashManager.hpp"
#include <iostream>
#include <array>

HashManager::HashManager(const std::string& path) : config_path(path) {}

bool HashManager::loadHashes() {
    std::ifstream file(config_path);
    if (!file.is_open()) {
        throw FileException("Не удалось открыть конфигурационный файл: " + config_path);
    }
    
    std::string hash;
    while (std::getline(file, hash)) {
        if (!hash.empty()) {
            malicious_hashes.insert(hash);
        }
    }
    
    std::cout << "Загружено " << malicious_hashes.size() << " хэшей вредоносных файлов\n";
    return true;
}

char HashManager::isMalicious(const std::string& hash) const {
    return malicious_hashes.find(hash) != malicious_hashes.end() ? 'y' : 'n';
}

std::string HashManager::computeMD5(int client_socket, size_t file_size) {
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) {
        throw CryptoException("Не удалось создать MD5 контекст");
    }
    
    if (EVP_DigestInit_ex(ctx, EVP_md5(), nullptr) != 1) {
        EVP_MD_CTX_free(ctx);
        throw CryptoException("Не удалось инициализировать MD5");
    }
    
    std::array<char, BUFFER_SIZE> buffer;
    size_t total_received = 0;
    
    try {
        while (total_received < file_size) {
            size_t to_read = std::min(BUFFER_SIZE, file_size - total_received);
            ssize_t bytes = recv(client_socket, buffer.data(), to_read, 0);
            
            if (bytes <= 0) {
                throw SocketException("Не удалось получить данные от клиента");
            }
            
            if (EVP_DigestUpdate(ctx, buffer.data(), bytes) != 1) {
                throw CryptoException("Не удалось обновить хэш");
            }
            
            total_received += bytes;
        }
        
        unsigned char digest[EVP_MAX_MD_SIZE];
        unsigned int digest_len = 0;
        
        if (EVP_DigestFinal_ex(ctx, digest, &digest_len) != 1) {
            throw CryptoException("Не удалось финализировать хэш");
        }
        
        std::stringstream ss;
        for (unsigned int i = 0; i < digest_len; ++i) {
            ss << std::hex << std::setw(2) << std::setfill('0') 
               << static_cast<int>(digest[i]);
        }
        
        EVP_MD_CTX_free(ctx);
        return ss.str();
        
    } catch (...) {
        EVP_MD_CTX_free(ctx);
        throw;
    }
}