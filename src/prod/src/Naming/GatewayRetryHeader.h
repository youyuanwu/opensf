// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Naming
{
    class GatewayRetryHeader : 
        public Transport::MessageHeader<Transport::MessageHeaderId::GatewayRetry>, 
        public Serialization::FabricSerializable
    {
    public:
        GatewayRetryHeader();

        explicit GatewayRetryHeader(std::uint64_t retryCount);

        GatewayRetryHeader(GatewayRetryHeader const & other);

        static GatewayRetryHeader FromMessage(Transport::Message &);
        
        __declspec(property(get=get_RetryCount)) std::uint64_t RetryCount;
        inline std::uint64_t get_RetryCount() const { return retryCount_; }

        void WriteTo(Common::TextWriter& w, Common::FormatOptions const& f) const;

        FABRIC_FIELDS_01(retryCount_);

    private:
        std::uint64_t retryCount_;
    };
}
