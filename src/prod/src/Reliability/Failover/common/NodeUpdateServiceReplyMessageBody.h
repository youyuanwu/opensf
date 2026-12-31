// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    class NodeUpdateServiceReplyMessageBody : public Serialization::FabricSerializable
    {
    public:

        NodeUpdateServiceReplyMessageBody()
        {
        }

        NodeUpdateServiceReplyMessageBody(std::wstring const& serviceName, std::uint64_t serviceInstance, std::uint64_t serviceUpdateVersion)
            : serviceName_(serviceName),
              serviceInstance_(serviceInstance),
              serviceUpdateVersion_(serviceUpdateVersion)
        {
        }

        __declspec (property(get=get_ServiceName)) std::wstring const& ServiceName;
        std::wstring const& get_ServiceName() const { return serviceName_; }

        __declspec (property(get=get_ServiceInstance)) std::uint64_t ServiceInstance;
        std::uint64_t get_ServiceInstance() const { return serviceInstance_; }

        __declspec (property(get=get_ServiceUpdateVersion)) std::uint64_t ServiceUpdateVersion;
        std::uint64_t get_ServiceUpdateVersion() const { return serviceUpdateVersion_; }

        void WriteTo(Common::TextWriter& w, Common::FormatOptions const&) const
        {
            w.WriteLine("{0} {1}:{2}", serviceName_, serviceInstance_, serviceUpdateVersion_);
        }

        void WriteToEtw(std::uint16_t contextSequenceId) const;

        FABRIC_FIELDS_03(serviceName_, serviceInstance_, serviceUpdateVersion_);

    private:

        std::wstring serviceName_;
        std::uint64_t serviceInstance_;
        std::uint64_t serviceUpdateVersion_;
    };
}
