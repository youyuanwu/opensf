// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <stddef.h>

#define DECLARE_SERIALIZATION_OVERHEAD_ESTIMATE( ) \
    public: \
    static Common::ErrorCode InitializeSerializationOverheadEstimate(); \
    static size_t SerializationOverheadEstimate;

#define DEFINE_SERIALIZATION_OVERHEAD_ESTIMATE( CLASS ) \
    size_t CLASS::SerializationOverheadEstimate = 0; \
    Common::ErrorCode CLASS::InitializeSerializationOverheadEstimate() \
    { \
        CLASS temp; \
        return Common::FabricSerializer::EstimateSize(temp, SerializationOverheadEstimate); \
    }

#define INITIALIZE_SIZE_ESTIMATION( CLASS ) \
    size_t CLASS::SerializationOverheadEstimate(0); \
    volatile bool CLASS::IsSerializationOverheadInitialized(false); \
    size_t CLASS::EstimateSize() const { \
        if (!IsSerializationOverheadInitialized) { \
            CLASS temp; \
            auto error = Common::FabricSerializer::EstimateSize(temp, SerializationOverheadEstimate); \
            if (error.IsSuccess()) { IsSerializationOverheadInitialized = true; } \
        } \
        return SerializationOverheadEstimate + EstimateDynamicSerializationSize(); \
    }

#define INITIALIZE_TEMPLATED_SIZE_ESTIMATION( CLASS ) \
    template<> size_t CLASS::SerializationOverheadEstimate(0); \
    template<> volatile bool CLASS::IsSerializationOverheadInitialized(false); \
    template<> size_t CLASS::EstimateSize() const { \
        if (!IsSerializationOverheadInitialized) { \
            CLASS temp; \
            auto error = Common::FabricSerializer::EstimateSize(temp, SerializationOverheadEstimate); \
            if (error.IsSuccess()) { IsSerializationOverheadInitialized = true; } \
        } \
        return SerializationOverheadEstimate + CLASS::EstimateDynamicSerializationSize(); \
    }

#define INITIALIZE_BASE_DYNAMIC_SIZE_ESTIMATION( CLASS ) \
    size_t CLASS::EstimateSize() const { \
        Common::Assert::TestAssert("EstimateSize on base class shouldn't be called"); \
        return EstimateDynamicSerializationSize(); \
    }
