// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include "Common/FabricSerialization.h"
#include "Common/ISizeEstimator.h"
#include "Common/IntegerTypes.h"
#include "Common/SizeEstimatorHelper.h"
#include "ServiceModel/reliability/failover/GenerationNumber.h"

namespace Common
{
    class FormatOptions;
    class TextWriter;
    class TraceEvent;
    class TraceEventContext;
}

namespace Naming
{
    class ServiceLocationVersion 
        : public Serialization::FabricSerializable
        , public Common::ISizeEstimator
    {
    public:
        ServiceLocationVersion()
          : fmVersion_(UnInitializedVersion)
          , storeVersion_(UnInitializedVersion)
          , generationNumber_(Reliability::GenerationNumber::Zero)
        {
        }

        ServiceLocationVersion(int64 fmVersion, Reliability::GenerationNumber const & generationNumber, int64 storeVersion)
          : fmVersion_(fmVersion)
          , storeVersion_(storeVersion)
          , generationNumber_(generationNumber)
        {
        }
        
        ServiceLocationVersion(
            ServiceLocationVersion const & other)
            : fmVersion_(other.fmVersion_)
            , storeVersion_(other.storeVersion_)
            , generationNumber_(other.generationNumber_)
        {
        }

        ServiceLocationVersion & operator = (ServiceLocationVersion const & other)
        {
            if (this != &other)
            {
                fmVersion_ = other.fmVersion_;
                storeVersion_ = other.storeVersion_;
                generationNumber_ = other.generationNumber_;
            }

            return *this;
        }
        
        __declspec(property(get=get_FMVersion)) int64 FMVersion;
        inline int64 get_FMVersion() const { return fmVersion_; }
        
        __declspec(property(get=get_Generation)) Reliability::GenerationNumber const & Generation;
        inline Reliability::GenerationNumber const & get_Generation() const { return generationNumber_; }

        __declspec(property(get=get_StoreVersion)) int64 StoreVersion;
        inline int64 get_StoreVersion() const { return storeVersion_; }

        bool IsUnInitialized() const 
        { 
            return fmVersion_ == UnInitializedVersion && 
                storeVersion_ == UnInitializedVersion && 
                generationNumber_ == Reliability::GenerationNumber::Zero;
        }

        int64 CompareTo(ServiceLocationVersion const & other) const;

        void WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name);
        void FillEventData(Common::TraceEventContext & context) const;
        
        FABRIC_FIELDS_03(fmVersion_, generationNumber_, storeVersion_);
        
        static int64 const UnInitializedVersion = -1;

        // No dynamic size overhead, just initialize the estimation
        BEGIN_DYNAMIC_SIZE_ESTIMATION()
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        int64 fmVersion_;
        int64 storeVersion_;
        Reliability::GenerationNumber generationNumber_;
    };
}
