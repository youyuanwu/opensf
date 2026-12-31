// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Management
{
    namespace ResourceMonitor
    {
        class ResourceMeasurement : public Serialization::FabricSerializable
        {
        public:

            ResourceMeasurement() = default;
            ResourceMeasurement(std::uint64_t memoryUsage, std::uint64_t totalCpuTime, Common::DateTime const & timeRead);

            __declspec(property(get = get_MemoryUsage,put=put_MemoryUsage)) std::uint64_t MemoryUsage;
            std::uint64_t get_MemoryUsage() const { return memoryUsage_; }
            void put_MemoryUsage(std::uint64_t value) { memoryUsage_ = value; }

            __declspec(property(get=get_CpuLoad,put=put_CpuLoad)) std::uint64_t TotalCpuTime;
            std::uint64_t get_CpuLoad() const { return totalCpuTime_; }
            void put_CpuLoad(std::uint64_t value) { totalCpuTime_ = value; }

            __declspec(property(get = get_Time,put=put_Time)) Common::DateTime TimeRead;
            Common::DateTime get_Time() const { return timeRead_; }
            void put_Time(Common::DateTime value) { timeRead_ = value; }

            void WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const;

            FABRIC_FIELDS_03(memoryUsage_, totalCpuTime_, timeRead_);

        private:
            std::uint64_t memoryUsage_;
            std::uint64_t totalCpuTime_;
            Common::DateTime timeRead_;
        };
    }
}
