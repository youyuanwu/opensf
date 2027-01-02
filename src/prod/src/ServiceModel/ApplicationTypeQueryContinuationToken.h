// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class ApplicationTypeQueryContinuationToken
        : public Serialization::FabricSerializable
    {
        DENY_COPY(ApplicationTypeQueryContinuationToken)

    public:

        ApplicationTypeQueryContinuationToken();

        ApplicationTypeQueryContinuationToken(
            std::wstring const & applicationTypeName,
            std::wstring const & applicationTypeVersion);

        ApplicationTypeQueryContinuationToken(ApplicationTypeQueryContinuationToken && other) = default;
        ApplicationTypeQueryContinuationToken & operator =(ApplicationTypeQueryContinuationToken && other) = default;
        virtual ~ApplicationTypeQueryContinuationToken();

        __declspec(property(get = get_ApplicationTypeName)) std::wstring const & ApplicationTypeName;
        std::wstring const & get_ApplicationTypeName() const { return applicationTypeName_; }

        __declspec(property(get = get_ApplicationTypeVersion)) std::wstring const & ApplicationTypeVersion;
        std::wstring const & get_ApplicationTypeVersion() const { return applicationTypeVersion_; }

        bool IsValid() const;

        void TakeContinuationTokenComponents(/* [out] */ std::wstring & typeName, /* [out] */ std::wstring & typeVersion);

        FABRIC_FIELDS_02(
            applicationTypeName_,
            applicationTypeVersion_)

    private:
        std::wstring applicationTypeName_;
        std::wstring applicationTypeVersion_;

    public:
        static constexpr auto json_fields = std::tuple{
            "Name", &ApplicationTypeQueryContinuationToken::applicationTypeName_,
            "Version", &ApplicationTypeQueryContinuationToken::applicationTypeVersion_};
    };
}
