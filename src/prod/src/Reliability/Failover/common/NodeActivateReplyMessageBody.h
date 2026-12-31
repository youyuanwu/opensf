// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    class NodeActivateReplyMessageBody  : public Serialization::FabricSerializable
    {
    public:
        NodeActivateReplyMessageBody()
        {
        }

        NodeActivateReplyMessageBody(std::int64_t sequenceNumber)
        : sequenceNumber_(sequenceNumber)
        {
        }

        __declspec(property(get=get_SequenceNumber)) std::int64_t SequenceNumber;
        std::int64_t get_SequenceNumber() const { return sequenceNumber_; }

        void WriteToEtw(std::uint16_t contextSequenceId) const;
        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_01(sequenceNumber_);

    private:
        std::int64_t sequenceNumber_;
    };
}

