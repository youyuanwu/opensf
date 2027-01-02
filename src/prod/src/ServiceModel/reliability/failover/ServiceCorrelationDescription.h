// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace Reliability
{
    class ServiceCorrelationDescription 
        : public Serialization::FabricSerializable
    {
    public:
        ServiceCorrelationDescription();

        ServiceCorrelationDescription(std::wstring const& serviceName, FABRIC_SERVICE_CORRELATION_SCHEME scheme);

        ServiceCorrelationDescription(ServiceCorrelationDescription const& other);

        ServiceCorrelationDescription(ServiceCorrelationDescription && other);

        ServiceCorrelationDescription & operator = (ServiceCorrelationDescription const& other);

        ServiceCorrelationDescription & operator = (ServiceCorrelationDescription && other);

        bool operator == (ServiceCorrelationDescription const & other) const;

        __declspec (property(get=get_ServiceName)) std::wstring const& ServiceName;
        std::wstring const& get_ServiceName() const { return serviceName_; }

        __declspec (property(get=get_Scheme)) FABRIC_SERVICE_CORRELATION_SCHEME Scheme;
        FABRIC_SERVICE_CORRELATION_SCHEME get_Scheme() const { return scheme_; }

        void WriteToEtw(std::uint16_t contextSequenceId) const;
        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

        FABRIC_FIELDS_02(serviceName_, scheme_);

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(serviceName_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:

        std::wstring serviceName_;
        FABRIC_SERVICE_CORRELATION_SCHEME scheme_;

    public:
        static constexpr auto json_fields = std::tuple{
            "ServiceName", &ServiceCorrelationDescription::serviceName_,
            "Scheme", Common::JsonWireMember<&ServiceCorrelationDescription::scheme_>{}};
    };
}

DEFINE_USER_ARRAY_UTILITY(Reliability::ServiceCorrelationDescription);
