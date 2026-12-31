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
        TcpFrameHeader(MessageUPtr const & message, byte securityProviderMask);

        bool Validate(bool firstFrame, byte expectedSecurityProviderMask, std::wstring const & traceId) const;

        std::uint32_t FrameLength() const;
        std::uint16_t HeaderLength() const;
        byte SecurityProviderMask() const;

        byte FrameHeaderCRC() const { return frameHeaderCRC_; }
        byte SetFrameHeaderCRC();

        std::uint32_t FrameBodyCRC() const { return frameBodyCRC_; }
        void SetFrameBodyCRC(std::uint32_t crc) { frameBodyCRC_ = crc; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;
        static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name);
        void FillEventData(Common::TraceEventContext & context) const;

        static constexpr size_t FrameSizeHardLimit() { return std::numeric_limits<decltype(frameLength_)>::max(); }

    private:
        std::uint32_t frameLength_;
        byte securityProviderMask_;
        byte frameHeaderCRC_= 0;
        std::uint16_t headerLength_;
        std::uint32_t frameBodyCRC_ = 0;
    };
}
