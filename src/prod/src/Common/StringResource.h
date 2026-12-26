// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include "Common/Global.h"
#include "Common/IntegerTypes.h"
#include "Common/RwLock.h"
#include <mutex>

namespace Common
{
#define DECLARE_SINGLETON_RESOURCE( TComponent ) \
    public: \
        TComponent(); \
        virtual ~TComponent(); \
        static TComponent & GetResources(); \
        static void Test_Reset(); \
    private: \
        static Common::Global<TComponent> Singleton; \
        mutable Common::RwLock lock_; \

#define DEFINE_SINGLETON_RESOURCE( TComponent ) \
    Common::Global<TComponent> TComponent::Singleton; \
    TComponent::TComponent() { } \
    TComponent::~TComponent() { } \
    TComponent & TComponent::GetResources() \
    { \
        static std::once_flag once; \
        std::call_once(once, [] { Singleton = Common::make_global<TComponent>(); }); \
        return *Singleton; \
    } \
    void TComponent::Test_Reset() \
    { \
        Singleton = Common::make_global<TComponent>(); \
    } \

#define DEFINE_STRING_RESOURCE( TComponent, TResource, ComponentName, ResourceName ) \
    public: \
        __declspec(property(get=get_##TResource)) std::wstring const & TResource; \
        std::wstring const & get_##TResource() const \
        { \
            { \
                Common::AcquireReadLock lock(lock_); \
                if (!TResource##_.empty()) { return TResource##_; } \
            } \
            Common::AcquireWriteLock lock(lock_); \
            if (TResource##_.empty()) { TResource##_ = Common::StringResource::Get(IDS_##ComponentName##_##ResourceName); } \
            return TResource##_; \
        } \
    private: \
        mutable std::wstring TResource##_; \

    struct StringResource
    {
        static std::wstring Get(uint);
    };
}
