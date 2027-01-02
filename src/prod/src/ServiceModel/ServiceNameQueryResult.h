// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class ServiceNameQueryResult 
        : public Serialization::FabricSerializable
    {
    public:
        ServiceNameQueryResult();
        explicit ServiceNameQueryResult(Common::Uri const & serviceName);

        ServiceNameQueryResult(ServiceNameQueryResult const & other) = default;
        ServiceNameQueryResult(ServiceNameQueryResult && other) = default;
        ServiceNameQueryResult & operator = (ServiceNameQueryResult const & other) = default;
        ServiceNameQueryResult & operator = (ServiceNameQueryResult && other) = default;

        __declspec(property(get=get_ServiceName)) Common::Uri const & ServiceName;
        Common::Uri const & get_ServiceName() const { return serviceName_; }
                
        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_SERVICE_NAME_QUERY_RESULT & publicQueryResult) const;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_SERVICE_NAME_QUERY_RESULT const& publicQueryResult);

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_01(serviceName_)

    private:
        Common::Uri serviceName_;

    public:
        static constexpr auto json_fields = std::tuple{
            "Name", Common::JsonWireMember<&ServiceNameQueryResult::serviceName_>{}};
    };
}
