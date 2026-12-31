// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace ServiceModel
{
    class ApplicationQueryDescription
    {
        DENY_COPY(ApplicationQueryDescription)

    public:
        ApplicationQueryDescription();
        ~ApplicationQueryDescription() = default;

        Common::ErrorCode FromPublicApi(FABRIC_APPLICATION_QUERY_DESCRIPTION const & appQueryDesc);

        void GetQueryArgumentMap(/* [out] */ QueryArgumentMap & argMap) const;
        Common::ErrorCode GetDescriptionFromQueryArgumentMap(QueryArgumentMap const & queryArgs);

        __declspec(property(get=get_ApplicationNameFilter, put = set_ApplicationNameFilter)) Common::NamingUri const & ApplicationNameFilter;
        __declspec(property(get=get_ApplicationTypeNameFilter, put = set_ApplicationTypeNameFilter)) std::wstring const & ApplicationTypeNameFilter;
        __declspec(property(get=get_ApplicationDefinitionKindFilter, put = set_ApplicationDefinitionKindFilter)) std::uint32_t const ApplicationDefinitionKindFilter;
        __declspec(property(get=get_ExcludeApplicationParameter, put = set_ExcludeApplicationParameter)) bool ExcludeApplicationParameters;
        __declspec(property(get = get_QueryPagingDescription, put = set_QueryPagingDescription)) QueryPagingDescriptionUPtr const & PagingDescription;

        // Get
        Common::NamingUri const & get_ApplicationNameFilter() const { return applicationNameFilter_; }
        std::wstring const & get_ApplicationTypeNameFilter() const { return applicationTypeNameFilter_; }
        std::uint32_t const get_ApplicationDefinitionKindFilter() const { return applicationDefinitionKindFilter_; }
        bool get_ExcludeApplicationParameter() const { return excludeApplicationParameters_; }
        QueryPagingDescriptionUPtr const & get_QueryPagingDescription() const { return queryPagingDescription_; }

        // Set
        void set_ExcludeApplicationParameter(bool const value) { excludeApplicationParameters_ = value; }
        void set_ApplicationTypeNameFilter(std::wstring && value) { applicationTypeNameFilter_ = std::move(value); }
        void set_ApplicationNameFilter(Common::NamingUri && value) { applicationNameFilter_ = std::move(value); }
        void set_ApplicationDefinitionKindFilter(std::uint32_t const value) { applicationDefinitionKindFilter_ = value; }
        void set_QueryPagingDescription(QueryPagingDescriptionUPtr && queryPagingDescription) { queryPagingDescription_ = std::move(queryPagingDescription); }

        bool IsExclusiveFilterHelper(bool const isValid, bool & hasFilterSet);
        void TakePagingDescription(/* [out] */ QueryPagingDescriptionUPtr & pagingDescription) { pagingDescription = std::move(queryPagingDescription_); }
        std::wstring GetApplicationNameString() const;

    private:
        Common::NamingUri applicationNameFilter_;
        std::wstring applicationTypeNameFilter_;
        std::uint32_t applicationDefinitionKindFilter_;
        bool excludeApplicationParameters_;
        QueryPagingDescriptionUPtr queryPagingDescription_;
    };
}
