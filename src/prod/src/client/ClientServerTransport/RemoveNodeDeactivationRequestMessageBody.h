// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    class RemoveNodeDeactivationRequestMessageBody : public ServiceModel::ClientServerMessageBody
    {
    public:

        RemoveNodeDeactivationRequestMessageBody()
        {
        }

        RemoveNodeDeactivationRequestMessageBody(std::wstring const& batchId, std::int64_t sequenceNumber)
            : batchId_(batchId),
              sequenceNumber_(sequenceNumber)
        {
        }

        __declspec (property(get=get_BatchId)) std::wstring const& BatchId;
        std::wstring const& get_BatchId() const { return batchId_; }

        __declspec (property(get=get_SequenceNumber)) std::int64_t SequenceNumber;
        std::int64_t get_SequenceNumber() const { return sequenceNumber_; }

        FABRIC_FIELDS_02(batchId_, sequenceNumber_);

    private:

        std::wstring batchId_;
        std::int64_t sequenceNumber_;
    };
}
