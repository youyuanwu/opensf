// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include "Common/FabricSerialization.h"
#include "Common/Win32Types.h"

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
        RolloutVersion(Common::Win32ULong major, Common::Win32ULong minor);
        RolloutVersion(RolloutVersion const & other);
        RolloutVersion(RolloutVersion && other);
        virtual ~RolloutVersion();

        static const RolloutVersion Zero;

        __declspec(property(get=get_Major)) Common::Win32ULong Major;
        Common::Win32ULong get_Major() const { return major_; }

        __declspec(property(get=get_Minor)) Common::Win32ULong Minor;
        Common::Win32ULong get_Minor() const { return minor_; }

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
        static Common::ErrorCode FromString(std::wstring const & rolloutVersionString, RolloutVersion & rolloutVersion);

        FABRIC_FIELDS_02(major_, minor_);

        const static RolloutVersion Invalid;
                
        static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name);

        void FillEventData(Common::TraceEventContext & context) const;

    private:
        Common::Win32ULong major_;
        Common::Win32ULong minor_;
    };
}
