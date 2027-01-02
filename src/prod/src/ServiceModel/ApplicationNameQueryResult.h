// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class ApplicationNameQueryResult 
        : public Serialization::FabricSerializable
    {
    public:
        ApplicationNameQueryResult();
        explicit ApplicationNameQueryResult(Common::Uri const & applicationName);
        
        ApplicationNameQueryResult(ApplicationNameQueryResult const & other) = default;
        ApplicationNameQueryResult & operator = (ApplicationNameQueryResult const & other) = default;
        
        ApplicationNameQueryResult(ApplicationNameQueryResult && other) = default;
        ApplicationNameQueryResult & operator = (ApplicationNameQueryResult && other) = default;

        __declspec(property(get=get_ApplicationName)) Common::Uri const & ApplicationName;
        Common::Uri const & get_ApplicationName() const { return applicationName_; }
        
        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_APPLICATION_NAME_QUERY_RESULT & publicQueryResult) const;

        Common::ErrorCode FromPublicApi(FABRIC_APPLICATION_NAME_QUERY_RESULT const& publicQueryResult);

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_01(applicationName_)

    private:
        Common::Uri applicationName_;

    public:
        static constexpr auto json_fields = std::tuple{
            "Name", Common::JsonWireMember<&ApplicationNameQueryResult::applicationName_>{}};
    };
}
