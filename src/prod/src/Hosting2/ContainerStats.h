// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Hosting2
{
    class CpuUsage : public Common::IFabricJsonSerializable
    {
    public:
        CpuUsage() = default;
        ~CpuUsage() = default;

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Number(CpuUsage::TotalUsageParameter, TotalUsage_, (TotalUsage_ != 0));
        }
    public:

        uint64 TotalUsage_;

        static Common::WStringLiteral const TotalUsageParameter;
    };

    class CpuStats : public Common::IFabricJsonSerializable
    {
    public:
        CpuStats() = default;
        ~CpuStats() = default;

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(CpuStats::CpuUsageParameter, CpuUsage_);
        }
    public:
        CpuUsage CpuUsage_;

        static Common::WStringLiteral const CpuUsageParameter;
    };

    class MemoryStats : public Common::IFabricJsonSerializable
    {
    public:
        MemoryStats() = default;
        ~MemoryStats() = default;

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Number(MemoryStats::MemoryUsageParameter, MemoryUsage_, (MemoryUsage_ != 0));
        }
    public:
        uint64 MemoryUsage_;

        static Common::WStringLiteral const MemoryUsageParameter;

    };

    class ContainerStatsResponse : public Common::IFabricJsonSerializable
    {
    public:
        ContainerStatsResponse() = default;
        ~ContainerStatsResponse() = default;

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(ContainerStatsResponse::ReadParameter, Read_);
            fields.Field(ContainerStatsResponse::CpuStatsParameter, CpuStats_);
            fields.Field(ContainerStatsResponse::MemoryStatsParameter, MemoryStats_);
        }
    public:
        CpuStats CpuStats_;
        MemoryStats MemoryStats_;
        Common::DateTime Read_;

        static Common::WStringLiteral const CpuStatsParameter;
        static Common::WStringLiteral const MemoryStatsParameter;
        static Common::WStringLiteral const ReadParameter;

    };
}
