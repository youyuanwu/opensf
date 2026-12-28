#pragma once

#include <mutex>
#include "Common/Global.h"

#define DEFINE_SINGLETON_COMPONENT_CONFIG(TConfig) \
    Common::Global<TConfig> TConfig::singletonConfig_; \
    TConfig & TConfig::GetConfig() \
    { \
        static std::once_flag once; \
        std::call_once(once, [] { singletonConfig_ = Common::make_global<TConfig>(); }); \
        return *singletonConfig_; \
    } \
    void TConfig::Test_Reset() \
    { \
        singletonConfig_ = Common::make_global<TConfig>(); \
    }
