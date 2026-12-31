// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    class NodeDeactivateRequestMessageBody : public Serialization::FabricSerializable
    {
    public:
        NodeDeactivateRequestMessageBody()
        {
        }

        NodeDeactivateRequestMessageBody(std::int64_t sequenceNumber, bool isFromFmm)
        : sequenceNumber_(sequenceNumber),
          isFromFmm_(isFromFmm)
        {
        }

        __declspec(property(get=get_SequenceNumber)) std::int64_t SequenceNumber;
        std::int64_t get_SequenceNumber() const { return sequenceNumber_; }

        __declspec(property(get=get_IsFromFmm)) bool IsFromFmm;
        bool get_IsFromFmm() const { return isFromFmm_; }

        __declspec(property(get = get_Sender)) Reliability::FailoverManagerId Sender;
        Reliability::FailoverManagerId get_Sender() const { return Reliability::FailoverManagerId(isFromFmm_); }

        void WriteToEtw(std::uint16_t contextSequenceId) const;
        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_02(sequenceNumber_, isFromFmm_);

    private:
        std::int64_t sequenceNumber_;
        bool isFromFmm_;
    };
}

