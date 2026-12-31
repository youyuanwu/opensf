// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Transport
{
    class RequestInstanceHeader 
        : public Transport::MessageHeader<Transport::MessageHeaderId::RequestInstance>
        , public Serialization::FabricSerializable
    {
    public:
        RequestInstanceHeader();

        explicit RequestInstanceHeader(std::int64_t instance);

        RequestInstanceHeader(RequestInstanceHeader const & other);
        
        __declspec(property(get=get_Instance)) std::int64_t Instance;
        inline std::int64_t get_Instance() const { return instance_; }

        void WriteTo(Common::TextWriter& w, Common::FormatOptions const& f) const;

        std::wstring ToString() const;

        FABRIC_FIELDS_01(instance_);

    private:
        std::int64_t instance_;
    };
}
