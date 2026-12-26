#include "novarix_engine.h"
#include "receiver.h"
#include <memory>
#include <mutex>
#include <string>
#include <spdlog/logger.h>
#include <spdlog/sinks/rotating_file_sink.h>

struct nm_engine {
    std::shared_ptr<spdlog::logger> log;
    std::mutex log_mutex;
    nm_log_callback callback = nullptr;
    void* user_data = nullptr;
    std::string last_error;
    std::mutex receiver_mutex;
    std::unique_ptr<novarix::core::Receiver> receiver;
};

static void emit_log(nm_engine* engine, nm_log_level level, const std::string& message) {
    if (!engine) return;
    nm_log_callback callback = nullptr;
    void* user_data = nullptr;
    {
        std::lock_guard<std::mutex> lock(engine->log_mutex);
        if (level == NM_LOG_ERROR) engine->last_error = message;
        callback = engine->callback;
        user_data = engine->user_data;
    }
    try {
        if (engine->log) {
            if (level == NM_LOG_ERROR) engine->log->error(message);
            else if (level == NM_LOG_WARN) engine->log->warn(message);
            else engine->log->info(message);
            engine->log->flush();
        }
    } catch (...) {
    }
    if (callback) callback(level, message.c_str(), user_data);
}

uint32_t __cdecl nm_abi_version(void) { return NM_ABI_VERSION; }

const char* __cdecl nm_engine_version(void) { return "1.0.0"; }

nm_result __cdecl nm_engine_create(const wchar_t* log_path, nm_engine** out_engine) {
    if (!log_path || !out_engine) return NM_INVALID_ARGUMENT;
    *out_engine = nullptr;
    try {
        auto sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(log_path, 1048576, 3);
        auto engine = std::make_unique<nm_engine>();
        engine->log = std::make_shared<spdlog::logger>("engine", sink);
        nm_engine* raw = engine.get();
        engine->receiver = std::make_unique<novarix::core::Receiver>(
            [raw](nm_log_level level, const std::string& message) { emit_log(raw, level, message); });
        emit_log(raw, NM_LOG_INFO, std::string("Engine created, version ") + nm_engine_version() + ".");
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
        {
            std::lock_guard<std::mutex> lock(owned->receiver_mutex);
            owned->receiver.reset();
        }
        emit_log(owned.get(), NM_LOG_INFO, "Engine destroyed.");
    } catch (...) {
    }
}

void __cdecl nm_engine_set_log_callback(nm_engine* engine, nm_log_callback callback, void* user_data) {
    if (!engine) return;
    std::lock_guard<std::mutex> lock(engine->log_mutex);
    engine->callback = callback;
    engine->user_data = user_data;
}

const char* __cdecl nm_engine_last_error(nm_engine* engine) {
    if (!engine) return "";
    std::lock_guard<std::mutex> lock(engine->log_mutex);
    return engine->last_error.c_str();
}

nm_result __cdecl nm_engine_start_receiver(nm_engine* engine, const nm_receiver_config* config) {
    if (!engine || !config || config->struct_size < sizeof(nm_receiver_config) || !config->name) return NM_INVALID_ARGUMENT;
    try {
        std::lock_guard<std::mutex> lock(engine->receiver_mutex);
        return engine->receiver->start(config->name, config->interface_index, config->port);
    } catch (...) {
        return NM_INTERNAL_ERROR;
    }
}

nm_result __cdecl nm_engine_stop_receiver(nm_engine* engine) {
    if (!engine) return NM_INVALID_ARGUMENT;
    try {
        std::lock_guard<std::mutex> lock(engine->receiver_mutex);
        engine->receiver->stop();
        return NM_OK;
    } catch (...) {
        return NM_INTERNAL_ERROR;
    }
}

nm_receiver_state __cdecl nm_engine_receiver_state(nm_engine* engine) {
    if (!engine) return NM_RECEIVER_STOPPED;
    try {
        std::lock_guard<std::mutex> lock(engine->receiver_mutex);
        return engine->receiver->state();
    } catch (...) {
        return NM_RECEIVER_FAILED;
    }
}

uint16_t __cdecl nm_engine_receiver_port(nm_engine* engine) {
    if (!engine) return 0;
    std::lock_guard<std::mutex> lock(engine->receiver_mutex);
    return engine->receiver->port();
}

uint32_t __cdecl nm_engine_connection_attempts(nm_engine* engine) {
    if (!engine) return 0;
    std::lock_guard<std::mutex> lock(engine->receiver_mutex);
    return engine->receiver->connection_attempts();
}
