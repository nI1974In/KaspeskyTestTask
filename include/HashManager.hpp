#pragma once

#include "common.hpp"
#include <unordered_set>
#include <fstream>

class HashManager {
private:
    std::unordered_set<std::string> malicious_hashes;
    std::string config_path;

public:
    explicit HashManager(const std::string& path);
    
    bool loadHashes();
    char isMalicious(const std::string& hash) const;
    size_t getHashCount() const { return malicious_hashes.size(); }
    
    static std::string computeMD5(int client_socket, size_t file_size);
};