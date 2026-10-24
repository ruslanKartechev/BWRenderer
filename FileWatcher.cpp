#include "FileWatcher.h"
#include <iostream>
#include "Engine.h"
#include "ProjectDefines.h"

FileWatcher::FileWatcher() {
    workerThread = std::jthread([this](std::stop_token stToken) { WatcherThreadLoop(stToken); });
}

fs::file_time_type FileWatcher::GetFileTime(const std::string& path) {
    std::error_code ec;
    fs::file_time_type time = fs::last_write_time(path, ec);
    return ec ? (fs::file_time_type::min)(): time;
}


void FileWatcher::WatchSettingsFile() {
    auto path = AssetManager::GetProjectSettingsPath();
    trackedSettings.path = std::string(path);
    trackedSettings.time = GetFileTime(path);
    trackedSettings.updated = false;
}

void FileWatcher::WatchShader(Shader& shader) {

    auto tv = GetFileTime(shader.GetVertexPath());
    TrackedShader entry{
        shader.GetName(),
        shader.GetVertexPath(),
        tv
    };
    std::lock_guard lock(queueMutex);
    trackedShaders.push_back(entry);
}

/// Executes on the main thread
void FileWatcher::ProcessReloads() {
    std::vector<TrackedShader> toReload;
    {
        std::lock_guard lock(queueMutex);
        toReload = reloadQueue;
        reloadQueue.clear();
    }
    Engine& engine = *(Engine::Self());

    for (const auto& h : toReload) {
#ifdef LOG_SHADER_WATCHER
        std::cout << "[ShaderWatcher] Recompiling shader:" << h.name << "\n";
#endif
        auto handle = engine.assetManager.FindShaderByName(h.name.c_str());
        if (handle.IsEmpty()) {
            std::cerr << "failed to find shader: " << h.name << std::endl;
            continue;
        }
        Shader& shader = engine.assetManager.shaders.GetItemRef(handle);
        shader.Recompile();
    }

    if (trackedSettings.updated) {
        trackedSettings.updated = false;
        engine.UpdateSettings();
    }


}


/// Executes on a background thread
void FileWatcher::WatcherThreadLoop(std::stop_token stopToken) {
    while (!stopToken.stop_requested()) {
        // sleep for 0.5 second
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        // scoped lock
        std::lock_guard lock(queueMutex);

        // Check project settings file if it exists
        if (trackedSettings.path.empty() == false) {
            auto newTime = GetFileTime(trackedSettings.path);

            if (newTime > trackedSettings.time) {
                trackedSettings.time = newTime;
                trackedSettings.updated = true;
            }
        }

        for (auto& shader : trackedShaders) {

            auto newVertTime = GetFileTime(shader.path);
            bool changed = false;
            if (newVertTime > shader.timer) {
                shader.timer = newVertTime;
                changed = true;
            }
            if (changed) {
                reloadQueue.push_back(shader);
#ifdef LOG_SHADER_WATCHER
                std::cout << "Change detected !!!!" << shader.name << std::endl;
#endif
            }
        }
    }
}


