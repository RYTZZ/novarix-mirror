#include <gtest/gtest.h>
#include "novarix_engine.h"

TEST(Engine, ReportsAbiVersion) { EXPECT_EQ(nm_abi_version(), NM_ABI_VERSION); }

TEST(Engine, RejectsNullArguments) {
    EXPECT_EQ(nm_engine_create(nullptr, nullptr), NM_INVALID_ARGUMENT);
}

TEST(Engine, CreatesAndDestroys) {
    nm_engine* engine = nullptr;
    ASSERT_EQ(nm_engine_create(L"test.log", &engine), NM_OK);
    ASSERT_NE(engine, nullptr);
    EXPECT_STREQ(nm_engine_last_error(engine), "");
    nm_engine_destroy(engine);
}

TEST(Engine, ReceiverStartsStopped) {
    nm_engine* engine = nullptr;
    ASSERT_EQ(nm_engine_create(L"test.log", &engine), NM_OK);
    EXPECT_EQ(nm_engine_receiver_state(engine), NM_RECEIVER_STOPPED);
    EXPECT_EQ(nm_engine_receiver_port(engine), 0);
    EXPECT_EQ(nm_engine_connection_attempts(engine), 0u);
    EXPECT_EQ(nm_engine_stop_receiver(engine), NM_OK);
    nm_engine_destroy(engine);
}

TEST(Engine, RejectsInvalidReceiverConfig) {
    nm_engine* engine = nullptr;
    ASSERT_EQ(nm_engine_create(L"test.log", &engine), NM_OK);
    EXPECT_EQ(nm_engine_start_receiver(engine, nullptr), NM_INVALID_ARGUMENT);
    nm_receiver_config config{};
    config.struct_size = 4;
    config.name = L"NOVARIX Mirror";
    EXPECT_EQ(nm_engine_start_receiver(engine, &config), NM_INVALID_ARGUMENT);
    config.struct_size = sizeof(config);
    config.name = L"bad.name";
    EXPECT_EQ(nm_engine_start_receiver(engine, &config), NM_INVALID_ARGUMENT);
    EXPECT_EQ(nm_engine_receiver_state(engine), NM_RECEIVER_FAILED);
    EXPECT_STRNE(nm_engine_last_error(engine), "");
    nm_engine_destroy(engine);
}

TEST(Engine, InvokesLogCallbackOnDestroy) {
    nm_engine* engine = nullptr;
    ASSERT_EQ(nm_engine_create(L"test.log", &engine), NM_OK);
    bool called = false;
    nm_engine_set_log_callback(
        engine,
        [](nm_log_level, const char*, void* ud) { *static_cast<bool*>(ud) = true; },
        &called);
    nm_engine_destroy(engine);
    EXPECT_TRUE(called);
}
