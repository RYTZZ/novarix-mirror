#pragma once
#include <stdint.h>

#ifdef NM_BUILD
#define NM_API __declspec(dllexport)
#else
#define NM_API __declspec(dllimport)
#endif

#define NM_ABI_VERSION 1

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nm_engine nm_engine;

typedef enum nm_result {
    NM_OK = 0,
    NM_INVALID_ARGUMENT = 1,
    NM_INTERNAL_ERROR = 2
} nm_result;

typedef enum nm_log_level {
    NM_LOG_INFO = 0,
    NM_LOG_WARN = 1,
    NM_LOG_ERROR = 2
} nm_log_level;

typedef void(__cdecl* nm_log_callback)(nm_log_level level, const char* message, void* user_data);

NM_API uint32_t __cdecl nm_abi_version(void);
NM_API const char* __cdecl nm_engine_version(void);
NM_API nm_result __cdecl nm_engine_create(const wchar_t* log_path, nm_engine** out_engine);
NM_API void __cdecl nm_engine_destroy(nm_engine* engine);
NM_API void __cdecl nm_engine_set_log_callback(nm_engine* engine, nm_log_callback callback, void* user_data);
NM_API const char* __cdecl nm_engine_last_error(nm_engine* engine);

#ifdef __cplusplus
}
#endif
