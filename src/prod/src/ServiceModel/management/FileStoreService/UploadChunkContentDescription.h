// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Management
{
    namespace FileStoreService
    {
        class UploadChunkContentDescription
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {

            DENY_COPY(UploadChunkContentDescription)
            DEFAULT_MOVE_CONSTRUCTOR(UploadChunkContentDescription)
            DEFAULT_MOVE_ASSIGNMENT(UploadChunkContentDescription)

        public:

            UploadChunkContentDescription();

            UploadChunkContentDescription(
                Common::Guid const & sessionId,
                std::uint64_t startPosition,
                std::uint64_t endPosition);

            __declspec(property(get = get_SessionId)) Common::Guid const & SessionId;
            Common::Guid const & get_SessionId() const { return sessionId_; }

            __declspec(property(get = get_StartPosition)) std::uint64_t StartPosition;
            inline std::uint64_t get_StartPosition() const { return startPosition_; }

            __declspec(property(get = get_EndPosition)) std::uint64_t EndPosition;
            inline std::uint64_t get_EndPosition() const { return endPosition_; }
        
            virtual void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

            FABRIC_FIELDS_03(sessionId_, startPosition_, endPosition_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Field(ServiceModel::Constants::SessionId, sessionId_);
                fields.Field(ServiceModel::Constants::StartPosition, startPosition_);
                fields.Field(ServiceModel::Constants::EndPosition, endPosition_);
            }

        private:
            Common::Guid sessionId_;
            std::uint64_t startPosition_;
            std::uint64_t endPosition_;
        };
    }
}
