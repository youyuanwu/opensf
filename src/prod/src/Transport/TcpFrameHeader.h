// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Transport
{
    class TcpFrameHeader
    {
    public:
        TcpFrameHeader();
        TcpFrameHeader(MessageUPtr const & message, std::uint8_t securityProviderMask);

        bool Validate(bool firstFrame, std::uint8_t expectedSecurityProviderMask, std::wstring const & traceId) const;

        std::uint32_t FrameLength() const;
        std::uint16_t HeaderLength() const;
        std::uint8_t SecurityProviderMask() const;

        std::uint8_t FrameHeaderCRC() const { return frameHeaderCRC_; }
        std::uint8_t SetFrameHeaderCRC();

        std::uint32_t FrameBodyCRC() const { return frameBodyCRC_; }
        void SetFrameBodyCRC(std::uint32_t crc) { frameBodyCRC_ = crc; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;
        static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name);
        void FillEventData(Common::TraceEventContext & context) const;

        static constexpr size_t FrameSizeHardLimit() { return std::numeric_limits<decltype(frameLength_)>::max(); }

    private:
        std::uint32_t frameLength_;
        std::uint8_t securityProviderMask_;
        std::uint8_t frameHeaderCRC_= 0;
        std::uint16_t headerLength_;
        std::uint32_t frameBodyCRC_ = 0;
    };
}
