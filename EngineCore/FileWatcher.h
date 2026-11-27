#pragma once
#include <filesystem>
#include <thread>
#include <mutex>
#include <vector>
#include <string>
#include <chrono>
#include "Shader.h"

namespace fs = std::filesystem;



struct FileWatcherTarget {
    std::string name;
    std::string path;
    fs::file_time_type timer;
    bool updated;
    int type; // 0 - config file, 1 - shader
    void (*callback)(std::string path);
};



class FileWatcher {
public:
    FileWatcher();

    void WatchShader(Shader& shader);

    void WatchConfigFile(std::string path, void (*updateCallback)(std::string path));
    // Called be the engine main loop from the main thread
    void CheckUpdates();

    void SetGlobalShaderReloadCallback(void (*ShaderReloadCallback)(std::string shaderName));

private:
    std::vector<FileWatcherTarget> trackedList;

    std::mutex queueMutex;
    std::jthread workerThread;
    FileWatcherTarget trackedSettings;

    static fs::file_time_type GetFileTime(const std::string& path);

    void WatcherThreadLoop(std::stop_token stopToken);

    void (*ShaderReloadCallback)(std::string shaderName) = nullptr;

};