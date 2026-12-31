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
        class ResourceUsage : public Serialization::FabricSerializable
        {
        public:

            ResourceUsage() = default;
            ResourceUsage(double cpuUsage, std::uint64_t memoryUsage, double cpuUsageRaw, std::uint64_t memoryUsageRaw);

            __declspec(property(get=get_CpuLoad,put=put_CpuLoad)) double CpuUsage;
            double get_CpuLoad() const { return cpuUsage_; }
            void put_CpuLoad(double value) { cpuUsage_ = value; }

            __declspec(property(get = get_MemoryUsage,put=put_MemoryUsage)) std::uint64_t MemoryUsage;
            std::uint64_t get_MemoryUsage() const { return memoryUsage_; }
            void put_MemoryUsage(std::uint64_t value) { memoryUsage_ = value; }

            __declspec(property(get = get_CpuLoadRaw, put = put_CpuLoadRaw)) double CpuUsageRaw;
            double get_CpuLoadRaw() const { return cpuUsageRaw_; }
            void put_CpuLoadRaw(double value) { cpuUsageRaw_ = value; }

            __declspec(property(get = get_MemoryUsageRaw, put = put_MemoryUsageRaw)) std::uint64_t MemoryUsageRaw;
            std::uint64_t get_MemoryUsageRaw() const { return memoryUsageRaw_; }
            void put_MemoryUsageRaw(std::uint64_t value) { memoryUsageRaw_ = value; }

            void WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const;

            FABRIC_FIELDS_04(cpuUsage_, memoryUsage_, cpuUsageRaw_, memoryUsageRaw_);

        private:
            //we send out adjusted cpu usage to PLB but trace out raw usage as well
            double cpuUsage_;
            std::uint64_t memoryUsage_;
            double cpuUsageRaw_;
            std::uint64_t memoryUsageRaw_;
        };
    }
}
