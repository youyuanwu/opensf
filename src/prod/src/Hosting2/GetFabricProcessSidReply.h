// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/IntegerTypes.h"

namespace Hosting2
{
    class GetFabricProcessSidReply : public Serialization::FabricSerializable
    {
    public:
        GetFabricProcessSidReply();
        GetFabricProcessSidReply(std::wstring const & fabricProcessSid, uint32 fabricProcessId);

        __declspec(property(get=get_FabricProcessSid)) std::wstring const & FabricProcessSid;
        std::wstring const & get_FabricProcessSid() const { return fabricProcessSid_; }

        __declspec(property(get=get_FabricProcessId)) uint32 FabricProcessId;
        uint32 get_FabricProcessId() const { return fabricProcessId_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;
        FABRIC_FIELDS_02(fabricProcessSid_, fabricProcessId_);

    private:
        std::wstring fabricProcessSid_;
        uint32 fabricProcessId_;
    };
}
