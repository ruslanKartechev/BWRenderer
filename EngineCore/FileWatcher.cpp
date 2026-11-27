#include "FileWatcher.h"
#include <iostream>
#include "ProjectDefines.h"

FileWatcher::FileWatcher() {
    workerThread = std::jthread(
            [this](std::stop_token stToken) {
                WatcherThreadLoop(stToken);
            }
        );
}


fs::file_time_type FileWatcher::GetFileTime(const std::string& path) {
    std::error_code ec;
    fs::file_time_type time = fs::last_write_time(path, ec);
    return ec ? (fs::file_time_type::min)(): time;
}



void FileWatcher::WatchShader(Shader& shader) {

    auto tv = GetFileTime(shader.GetVertexPath());
    FileWatcherTarget entry{
        shader.GetName(),
        shader.GetVertexPath(),
        tv,
        false,
        1,
        nullptr,
    };
    std::lock_guard lock(queueMutex);
    trackedList.push_back(entry);
}

void FileWatcher::WatchConfigFile(std::string path, void (*updateCallback)(std::string path)) {

    auto tv = GetFileTime(path);
    FileWatcherTarget entry{
        "",
        path,
        tv,
        false,
        0,
        updateCallback,
    };
    std::lock_guard lock(queueMutex);
    trackedList.push_back(entry);
}




/// Executes on the main thread
void FileWatcher::CheckUpdates() {
    std::vector<FileWatcherTarget> toReload;
    {
        std::lock_guard lock(queueMutex);
        for (auto& entry : trackedList) {
            if (entry.updated) {
                entry.updated = false;
                toReload.push_back(entry);
            }
        }
    }
    for (const auto& entry : toReload) {
#ifdef LOG_FILE_WATCHER_DETECTION
        std::cout << "[ShaderWatcher] FileUpdateDetected" << entry.name << "\n";
#endif
        switch (entry.type) {
            case 0:
                if (entry.callback != nullptr) {
                    entry.callback(entry.path);
                }
                break;
            case 1:
                if (entry.callback != nullptr) {
                    entry.callback(entry.name);
                }
                else if (ShaderReloadCallback != nullptr) {
                    ShaderReloadCallback(entry.name);
                }
                break;
        }
    }
    toReload.clear();
}


/// Executes on a background thread
void FileWatcher::WatcherThreadLoop(std::stop_token stopToken) {
    while (!stopToken.stop_requested()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(FILE_WATCHER_SLEEP_DURATION_MS));
        if (stopToken.stop_requested()) {
            return;
        }
        // scoped lock
        std::lock_guard lock(queueMutex);
        for (auto& shader : trackedList) {
            auto newVertTime = GetFileTime(shader.path);
            if (newVertTime > shader.timer) {
                shader.timer = newVertTime;
                shader.updated = true;
#ifdef LOG_FILE_WATCHER_DETECTION
                std::cout << "[FileWatcher] Updated: " << shader.name << std::endl;
#endif
            }
        }
    }
}


void FileWatcher::SetGlobalShaderReloadCallback(void (*callback)(std::string shaderName)) {
    this->ShaderReloadCallback = callback;
}
