// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Hosting2
{

    class RegisterFabricActivatorClientRequest : public Serialization::FabricSerializable
    {
    public:
        RegisterFabricActivatorClientRequest();
        RegisterFabricActivatorClientRequest(
            std::uint32_t parentProcessId,
            std::wstring const & nodeId,
            std::uint64_t nodeInstanceId = 0);
            
        __declspec(property(get=get_ProcessId)) std::uint32_t ParentProcessId;
        std::uint32_t get_ProcessId() const { return parentProcessId_; }

        __declspec(property(get=get_NodeId)) std::wstring const & NodeId;
        std::wstring const & get_NodeId() const { return nodeId_; }

        __declspec(property(get=get_NodeInstanceId)) std::uint64_t NodeInstanceId;
        std::uint64_t get_NodeInstanceId() const { return nodeInstanceId_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_03(parentProcessId_, nodeId_, nodeInstanceId_);

    private:
        std::uint32_t parentProcessId_;
        std::wstring nodeId_;
        std::uint64_t nodeInstanceId_;
    };
}
