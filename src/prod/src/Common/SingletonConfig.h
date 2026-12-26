// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <mutex>

#define DECLARE_SINGLETON_CONFIG(TConfig)                                                                               \
    public:                                                                                                             \
        static TConfig & GetConfig();                                                                                   \
        static void Test_Reset();                                                                                     \
        virtual ~TConfig();                                                                                             \
    private:                                                                                                            \
        static std::unique_ptr<TConfig> singletonConfig_;                                                               \
        TConfig();

#define DEFINE_SINGLETON_CONFIG(TConfig)                                                                                \
    std::unique_ptr<TConfig> TConfig::singletonConfig_;                                                                 \
                                                                                                                        \
    TConfig & TConfig::GetConfig()                                                                                      \
    {                                                                                                                   \
        static std::once_flag once;                                                                                     \
        std::call_once(once, [] { singletonConfig_.reset(new TConfig()); });                                            \
        return *singletonConfig_;                                                                                       \
    }                                                                                                                   \
                                                                                                                        \
    /* This should only be called from a test */                                                                        \
    void TConfig::Test_Reset()                                                                                        \
    {                                                                                                                   \
        singletonConfig_.reset(new TConfig());                                                                          \
    }
