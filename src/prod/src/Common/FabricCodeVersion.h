// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <string>
#include "Common/ErrorCode.h"
#include "Common/FabricSerialization.h"
#include "Common/GlobalFwd.h"

namespace Common
{
    class FormatOptions;
    class TextWriter;
    class TraceEvent;
    class TraceEventContext;

    class FabricCodeVersion : public Serialization::FabricSerializable
    {
    public:
        static Global<FabricCodeVersion> Invalid;
        static Global<FabricCodeVersion> Default;        
        static Global<FabricCodeVersion> Baseline;
        static Global<FabricCodeVersion> MinCompatible;

        FabricCodeVersion();
        FabricCodeVersion(unsigned int majorVersion, unsigned int minorVersion, unsigned int buildVersion, unsigned int hotfixVersion);
        FabricCodeVersion(FabricCodeVersion const & other);
        FabricCodeVersion(FabricCodeVersion && other);
        virtual ~FabricCodeVersion();

        __declspec(property(get=get_MajorVersion)) unsigned int MajorVersion;
        unsigned int get_MajorVersion() const { return majorVersion_; }

        __declspec(property(get=get_MinorVersion)) unsigned int MinorVersion;
        unsigned int get_MinorVersion() const { return minorVersion_; }

        __declspec(property(get=get_BuildVersion)) unsigned int BuildVersion;
        unsigned int get_BuildVersion() const { return buildVersion_; }

        __declspec(property(get=get_HotfixVersion)) unsigned int HotfixVersion;
        unsigned int get_HotfixVersion() const { return hotfixVersion_; }

        __declspec(property(get=get_IsValid)) bool IsValid;
        bool get_IsValid() const;

        bool IsBaseline() const;

        FabricCodeVersion const & operator = (FabricCodeVersion const & other);
        FabricCodeVersion const & operator = (FabricCodeVersion && other);

        int compare(FabricCodeVersion const & other) const;
        bool operator < (FabricCodeVersion const & other) const;
        bool operator == (FabricCodeVersion const & other) const;
        bool operator != (FabricCodeVersion const & other) const;

        void WriteTo(/* [in] */ TextWriter&, FormatOptions const &) const;
        
        std::wstring ToString() const;
        static ErrorCode FromString(std::wstring const & fabricCodeVersionString, /* [out] */ FabricCodeVersion & fabricCodeVersion);
        static bool TryParse(std::wstring const &, /* [out] */ FabricCodeVersion &);
        
        FABRIC_FIELDS_04(majorVersion_, minorVersion_, buildVersion_, hotfixVersion_);

        static std::string AddField(TraceEvent & traceEvent, std::string const & name);
        void FillEventData(TraceEventContext & context) const;

    private:
        unsigned int majorVersion_;
        unsigned int minorVersion_;
        unsigned int buildVersion_;
        unsigned int hotfixVersion_;

        static GlobalWString Delimiter;
    };
}
DEFINE_USER_ARRAY_UTILITY(Common::FabricCodeVersion);
