#pragma once

#include <mutex>
#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/Global.h"
#endif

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
