
#include "StatsManager.hpp"
#include <fcntl.h>
#include <sys/stat.h>
#include <cstring>

StatsManager::StatsManager(const std::string& req_fifo, const std::string& resp_fifo)
    : shared_data(nullptr), req_fifo_path(req_fifo), resp_fifo_path(resp_fifo),
      req_fd(-1), resp_fd(-1), is_fifo_process(false) {
    createFifos();
}

StatsManager::~StatsManager() {
    if (!is_fifo_process && shared_data) {
        sem_destroy(&shared_data->counter_mutex);
        sem_destroy(&shared_data->map_mutex);
        munmap(shared_data, sizeof(SharedData));
    }
    
    if (req_fd != -1) close(req_fd);
    if (resp_fd != -1) close(resp_fd);
}

void StatsManager::createFifos() {
    mkfifo(req_fifo_path.c_str(), 0666);
    mkfifo(resp_fifo_path.c_str(), 0666);
}

void StatsManager::initSharedMemory() {
    shared_data = static_cast<SharedData*>(mmap(
        nullptr, sizeof(SharedData), PROT_READ | PROT_WRITE,
        MAP_SHARED | MAP_ANONYMOUS, -1, 0
    ));
    
    if (shared_data == MAP_FAILED) {
        throw std::runtime_error("Не удалось создать разделённую память");
    }
    
    shared_data->client_count = 0;
    shared_data->hash_count = 0;
    
    if (sem_init(&shared_data->counter_mutex, 1, 1) == -1 ||
        sem_init(&shared_data->map_mutex, 1, 1) == -1) {
        munmap(shared_data, sizeof(SharedData));
        throw std::runtime_error("Не удалось инициализировать семафоры");
    }
}

void StatsManager::startFifoProcess() {
    pid_t pid = fork();
    
    if (pid == 0) {
        is_fifo_process = true;
        openFifos();
        handleFifoRequests();
        exit(0);
    } else if (pid < 0) {
        throw std::runtime_error("Не удалось создать процесс для обработки FIFO");
    }
}

void StatsManager::openFifos() {
    req_fd = open(req_fifo_path.c_str(), O_RDONLY);
    resp_fd = open(resp_fifo_path.c_str(), O_WRONLY);
    
    if (req_fd == -1 || resp_fd == -1) {
        throw std::runtime_error("Не удалось открыть FIFO файлы");
    }
}

void StatsManager::handleFifoRequests() {
    while (true) {
        char cmd;
        if (read(req_fd, &cmd, 1) <= 0) continue;
        
        if (cmd == 's') {
            sem_wait(&shared_data->counter_mutex);
            int clients = shared_data->client_count;
            sem_post(&shared_data->counter_mutex);
            
            sem_wait(&shared_data->map_mutex);
            int hash_count = shared_data->hash_count;
            
            write(resp_fd, &clients, sizeof(int));
            write(resp_fd, &hash_count, sizeof(int));
            
            for (int i = 0; i < hash_count; ++i) {
                write(resp_fd, &shared_data->hashes[i], sizeof(HashCounter));
            }
            
            sem_post(&shared_data->map_mutex);
        }
    }
}

void StatsManager::updateClientCount() {
    sem_wait(&shared_data->counter_mutex);
    shared_data->client_count++;
    sem_post(&shared_data->counter_mutex);
}

void StatsManager::updateHashCount(const std::string& hash) {
    sem_wait(&shared_data->map_mutex);
    
    for (int i = 0; i < shared_data->hash_count; ++i) {
        if (strcmp(shared_data->hashes[i].hash, hash.c_str()) == 0) {
            shared_data->hashes[i].count++;
            sem_post(&shared_data->map_mutex);
            return;
        }
    }
    
    if (shared_data->hash_count < MAX_HASHES) {
        strncpy(shared_data->hashes[shared_data->hash_count].hash, 
                hash.c_str(), HASH_SIZE);
        shared_data->hashes[shared_data->hash_count].hash[HASH_SIZE - 1] = '\0';
        shared_data->hashes[shared_data->hash_count].count = 1;
        shared_data->hash_count++;
    }
    
    sem_post(&shared_data->map_mutex);
}

void StatsManager::cleanupFifos(const std::string& req_fifo, const std::string& resp_fifo) {
    unlink(req_fifo.c_str());
    unlink(resp_fifo.c_str());
}