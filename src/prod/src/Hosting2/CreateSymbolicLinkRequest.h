// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/IntegerTypes.h"

namespace Hosting2
{

    class CreateSymbolicLinkRequest : public Serialization::FabricSerializable
    {
    public:
        CreateSymbolicLinkRequest();
        CreateSymbolicLinkRequest(
            std::vector<ArrayPair<std::wstring, std::wstring>> const & symbolicLinks,
            uint32 flags);

        __declspec(property(get=get_SymbolicLinks)) std::vector<ArrayPair<std::wstring, std::wstring>> const & SymbolicLinks;
        std::vector<ArrayPair<std::wstring, std::wstring>> const & get_SymbolicLinks() const { return symbolicLinks_; }

        __declspec(property(get=get_Flags)) uint32 Flags;
        uint32 get_Flags() const { return flags_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_02(symbolicLinks_, flags_);

    private:
        std::vector<ArrayPair<std::wstring, std::wstring>> symbolicLinks_;
        uint32 flags_;
    };

    Common::ErrorCode CreateSymbolicLinks(CreateSymbolicLinkRequest const & request, std::wstring const & traceId);
}
