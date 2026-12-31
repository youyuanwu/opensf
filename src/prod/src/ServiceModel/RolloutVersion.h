// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>
#include "Common/FabricSerialization.h"

namespace Common
{
    class ErrorCode;
    class FormatOptions;
    class TextWriter;
    class TraceEvent;
    class TraceEventContext;
}

namespace ServiceModel
{
    class RolloutVersion : public Serialization::FabricSerializable
    {
    public:
        RolloutVersion();
        RolloutVersion(std::uint32_t major, std::uint32_t minor);
        RolloutVersion(RolloutVersion const & other);
        RolloutVersion(RolloutVersion && other);
        virtual ~RolloutVersion();

        static const RolloutVersion Zero;

        __declspec(property(get=get_Major)) std::uint32_t Major;
        std::uint32_t get_Major() const { return major_; }

        __declspec(property(get=get_Minor)) std::uint32_t Minor;
        std::uint32_t get_Minor() const { return minor_; }

        RolloutVersion NextMajor() const;
        RolloutVersion NextMinor() const;

        RolloutVersion const & operator = (RolloutVersion const & other);
        RolloutVersion const & operator = (RolloutVersion && other);

        bool operator == (RolloutVersion const & other) const;
        bool operator != (RolloutVersion const & other) const;

        int compare(RolloutVersion const & other) const;
        bool operator < (RolloutVersion const & other) const;

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

        std::wstring ToString() const;
        static Common::ErrorCode FromString(std::wstring const & rolloutVersionString, /* [out] */ RolloutVersion & rolloutVersion);

        FABRIC_FIELDS_02(major_, minor_);

        const static RolloutVersion Invalid;
                
        static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name);

        void FillEventData(Common::TraceEventContext & context) const;

    private:
        std::uint32_t major_;
        std::uint32_t minor_;
    };
}
