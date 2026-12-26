#include "novarix_engine.h"
#include <memory>
#include <mutex>
#include <string>
#include <spdlog/logger.h>
#include <spdlog/sinks/rotating_file_sink.h>

struct nm_engine {
    std::shared_ptr<spdlog::logger> log;
    std::mutex mutex;
    nm_log_callback callback = nullptr;
    void* user_data = nullptr;
    std::string last_error;
};

static void emit_log(nm_engine* engine, nm_log_level level, const std::string& msg) {
    if (!engine) return;
    nm_log_callback cb = nullptr;
    void* ud = nullptr;
    {
        std::lock_guard<std::mutex> lock(engine->mutex);
        if (level == NM_LOG_ERROR) {
            engine->last_error = msg;
        }
        cb = engine->callback;
        ud = engine->user_data;
    }
    if (cb) {
        cb(level, msg.c_str(), ud);
    }
}

uint32_t __cdecl nm_abi_version(void) { return NM_ABI_VERSION; }

const char* __cdecl nm_engine_version(void) { return "0.1.0"; }

nm_result __cdecl nm_engine_create(const wchar_t* log_path, nm_engine** out_engine) {
    if (!log_path || !out_engine) return NM_INVALID_ARGUMENT;
    *out_engine = nullptr;
    try {
        auto sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(log_path, 1048576, 3);
        auto engine = std::make_unique<nm_engine>();
        engine->log = std::make_shared<spdlog::logger>("engine", sink);
        engine->log->info("engine created, version {}", nm_engine_version());
        engine->log->flush();
        *out_engine = engine.release();
        return NM_OK;
    } catch (...) {
        return NM_INTERNAL_ERROR;
    }
}

void __cdecl nm_engine_destroy(nm_engine* engine) {
    std::unique_ptr<nm_engine> owned(engine);
    if (!owned) return;
    try {
        owned->log->info("engine destroyed");
        emit_log(owned.get(), NM_LOG_INFO, "engine destroyed");
    } catch (...) {
    }
}

void __cdecl nm_engine_set_log_callback(nm_engine* engine, nm_log_callback callback, void* user_data) {
    if (!engine) return;
    std::lock_guard<std::mutex> lock(engine->mutex);
    engine->callback = callback;
    engine->user_data = user_data;
}

const char* __cdecl nm_engine_last_error(nm_engine* engine) {
    if (!engine) return "";
    std::lock_guard<std::mutex> lock(engine->mutex);
    return engine->last_error.c_str();
}
