// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    class DeactivateNodeRequestMessageBody : public Serialization::FabricSerializable
    {
    public:

        DeactivateNodeRequestMessageBody()
        {
        }

        DeactivateNodeRequestMessageBody(Federation::NodeId nodeId, FABRIC_NODE_DEACTIVATION_INTENT deactivationIntent, std::int64_t sequenceNumber)
            : nodeId_(nodeId),
              deactivationIntent_(deactivationIntent),
              sequenceNumber_(sequenceNumber)
        {
        }

        __declspec (property(get=get_NodeId)) Federation::NodeId NodeId;
        Federation::NodeId get_NodeId() const { return nodeId_; }

        __declspec (property(get=get_DeactivationIntent)) FABRIC_NODE_DEACTIVATION_INTENT DeactivationIntent;
        FABRIC_NODE_DEACTIVATION_INTENT get_DeactivationIntent() const { return deactivationIntent_; }

        __declspec (property(get=get_SequenceNumber)) std::int64_t SequenceNumber;
        std::int64_t get_SequenceNumber() const { return sequenceNumber_; }

        FABRIC_FIELDS_03(nodeId_, deactivationIntent_, sequenceNumber_);

    private:

        Federation::NodeId nodeId_;
        FABRIC_NODE_DEACTIVATION_INTENT deactivationIntent_;
        std::int64_t sequenceNumber_;
    };
}
