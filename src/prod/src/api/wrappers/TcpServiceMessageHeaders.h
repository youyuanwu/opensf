// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>

namespace Api
{
    class TcpServiceMessageHeader : public Transport::MessageHeader<Transport::MessageHeaderId::TcpServiceMessageHeader>
        , public Serialization::FabricSerializable
    {
    public:
        TcpServiceMessageHeader() {}

        TcpServiceMessageHeader(
            std::byte const * bytes, std::size_t size)
            : headers_(bytes, bytes + size)
        {
        }

        __declspec(property(get = get_Headers))std::vector<std::byte>  Headers;
        std::vector<std::byte> const &  get_Headers() const
        {
            return headers_;
        }
  
        FABRIC_FIELDS_01(headers_);

    private:
        std::vector<std::byte>  headers_;
    };
}
