// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    class ServiceTypeUpdateReplyMessageBody : public Serialization::FabricSerializable
    {
    public:
        ServiceTypeUpdateReplyMessageBody()
        {
        }

        ServiceTypeUpdateReplyMessageBody(std::uint64_t sequenceNumber)
            : sequenceNumber_(sequenceNumber)
        {
        }

        __declspec (property(get=get_SequenceNumber)) std::uint64_t SequenceNumber;
        std::uint64_t get_SequenceNumber() const { return sequenceNumber_; }

        FABRIC_FIELDS_01(sequenceNumber_);

    private:

        std::uint64_t sequenceNumber_;
    };
}
