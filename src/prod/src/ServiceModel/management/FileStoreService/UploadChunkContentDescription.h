// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace Management
{
    namespace FileStoreService
    {
        class UploadChunkContentDescription
            : public Serialization::FabricSerializable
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

        private:
            Common::Guid sessionId_;
            std::uint64_t startPosition_;
            std::uint64_t endPosition_;

        public:
            static constexpr auto json_fields = std::tuple{
                "SessionId", Common::JsonWireMember<&UploadChunkContentDescription::sessionId_>{},
                "StartPosition", Common::JsonWireMember<&UploadChunkContentDescription::startPosition_>{},
                "EndPosition", Common::JsonWireMember<&UploadChunkContentDescription::endPosition_>{}};
        };
    }
}
