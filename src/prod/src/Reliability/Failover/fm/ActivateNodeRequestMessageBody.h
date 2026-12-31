// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    class ActivateNodeRequestMessageBody : public Serialization::FabricSerializable
    {
    public:

        ActivateNodeRequestMessageBody()
        {
        }

        ActivateNodeRequestMessageBody(Federation::NodeId nodeId, std::int64_t sequenceNumber)
            : nodeId_(nodeId), sequenceNumber_(sequenceNumber)
        {
        }

        __declspec (property(get=get_NodeId)) Federation::NodeId NodeId;
        Federation::NodeId get_NodeId() const { return nodeId_; }

        __declspec (property(get=get_SequenceNumber)) std::int64_t SequenceNumber;
        std::int64_t get_SequenceNumber() const { return sequenceNumber_; }

        FABRIC_FIELDS_02(nodeId_, sequenceNumber_);

    private:

        Federation::NodeId nodeId_;
        std::int64_t sequenceNumber_;
    };
}
