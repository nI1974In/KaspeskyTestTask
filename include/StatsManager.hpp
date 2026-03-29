#pragma once

#include "common.hpp"
#include <sys/mman.h>
#include <semaphore.h>

class StatsManager {
private:
    SharedData* shared_data;
    std::string req_fifo_path;
    std::string resp_fifo_path;
    int req_fd;
    int resp_fd;
    bool is_fifo_process;

public:
    StatsManager(const std::string& req_fifo, const std::string& resp_fifo);
    ~StatsManager();
    
    void initSharedMemory();
    void startFifoProcess();
    void updateClientCount();
    void updateHashCount(const std::string& hash);
    SharedData* getSharedData() const { return shared_data; }
    
    static void cleanupFifos(const std::string& req_fifo, const std::string& resp_fifo);
    
private:
    void createFifos();
    void openFifos();
    void handleFifoRequests();
};