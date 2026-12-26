#pragma once
#include <stdint.h>
#include <wchar.h>

#ifdef NM_BUILD
#define NM_API __declspec(dllexport)
#else
#define NM_API __declspec(dllimport)
#endif

#define NM_ABI_VERSION 2

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nm_engine nm_engine;

typedef enum nm_result {
    NM_OK = 0,
    NM_INVALID_ARGUMENT = 1,
    NM_INTERNAL_ERROR = 2,
    NM_ALREADY_RUNNING = 3,
    NM_NETWORK_ERROR = 4
} nm_result;

typedef enum nm_log_level {
    NM_LOG_INFO = 0,
    NM_LOG_WARN = 1,
    NM_LOG_ERROR = 2
} nm_log_level;

typedef enum nm_receiver_state {
    NM_RECEIVER_STOPPED = 0,
    NM_RECEIVER_STARTING = 1,
    NM_RECEIVER_ADVERTISING = 2,
    NM_RECEIVER_FAILED = 3
} nm_receiver_state;

typedef struct nm_receiver_config {
    uint32_t struct_size;
    const wchar_t* name;
    uint32_t interface_index;
    uint16_t port;
} nm_receiver_config;

typedef void(__cdecl* nm_log_callback)(nm_log_level level, const char* message, void* user_data);

NM_API uint32_t __cdecl nm_abi_version(void);
NM_API const char* __cdecl nm_engine_version(void);
NM_API nm_result __cdecl nm_engine_create(const wchar_t* log_path, nm_engine** out_engine);
NM_API void __cdecl nm_engine_destroy(nm_engine* engine);
NM_API void __cdecl nm_engine_set_log_callback(nm_engine* engine, nm_log_callback callback, void* user_data);
NM_API const char* __cdecl nm_engine_last_error(nm_engine* engine);
NM_API nm_result __cdecl nm_engine_start_receiver(nm_engine* engine, const nm_receiver_config* config);
NM_API nm_result __cdecl nm_engine_stop_receiver(nm_engine* engine);
NM_API nm_receiver_state __cdecl nm_engine_receiver_state(nm_engine* engine);
NM_API uint16_t __cdecl nm_engine_receiver_port(nm_engine* engine);
NM_API uint32_t __cdecl nm_engine_connection_attempts(nm_engine* engine);

#ifdef __cplusplus
}
#endif
