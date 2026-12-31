// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Federation
{
    class SiteNodeSavedInfo  : public Serialization::FabricSerializable
    {    
    public:
        explicit SiteNodeSavedInfo(std::uint64_t inVal):instanceId_(inVal){};

        __declspec (property(get=getInstanceId,put=setInstanceId)) std::uint64_t InstanceId;

        std::uint64_t getInstanceId() const { return instanceId_; }
        void setInstanceId(std::uint64_t inInsId) { instanceId_ = inInsId; }

        void WriteTo(Common::TextWriter& w, Common::FormatOptions const&) const
        {
            w.Write("{0}", instanceId_ );
        };
        
        FABRIC_FIELDS_01(instanceId_);    

    private:
        std::uint64_t instanceId_;
    }; 
}
