// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Transport
{
    class RetryHeader : public MessageHeader<MessageHeaderId::Retry>, public Serialization::FabricSerializable
    {
    public:
        RetryHeader() : retryCount_(0) { }
        RetryHeader(std::int32_t retryCount) : retryCount_(retryCount) { }

        __declspec(property(get=get_RetryCount)) std::int32_t const & RetryCount;

        std::int32_t const & get_RetryCount() const { return retryCount_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
        {
            w << retryCount_;
        }

        FABRIC_FIELDS_01(retryCount_);
    private:
        std::int32_t retryCount_;
    };
}
