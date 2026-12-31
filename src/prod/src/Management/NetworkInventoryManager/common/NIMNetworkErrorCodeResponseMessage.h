// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Management
{
    namespace NetworkInventoryManager
    {
        // Message to request message loop test.
        class NetworkErrorCodeResponseMessage : public Serialization::FabricSerializable
        {
        public:
            NetworkErrorCodeResponseMessage()
            {}

            NetworkErrorCodeResponseMessage(
                std::uint64_t sequenceNumber,
                const Common::ErrorCode & errorCode)
                : sequenceNumber_(sequenceNumber),
                errorCode_(errorCode)
            {
            }
            
            __declspec(property(get=get_SequenceNumber)) std::uint64_t SequenceNumber;
            std::uint64_t get_SequenceNumber() const { return sequenceNumber_; }

            __declspec(property(get = get_ErrorCode, put = set_ErrorCode)) Common::ErrorCode ErrorCode;
            Common::ErrorCode get_ErrorCode() const { return errorCode_; }
            void set_ErrorCode(const Common::ErrorCode value) { errorCode_ = value; }

            void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

            static const std::wstring ActionName;

            FABRIC_FIELDS_02(sequenceNumber_, errorCode_);

        private:
            std::uint64_t sequenceNumber_;
            Common::ErrorCode errorCode_;
        };
    }
}

