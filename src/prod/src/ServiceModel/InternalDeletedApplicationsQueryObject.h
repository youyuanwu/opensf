// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class InternalDeletedApplicationsQueryObject
        : public Serialization::FabricSerializable
    {
    public:
        InternalDeletedApplicationsQueryObject();
        InternalDeletedApplicationsQueryObject(std::vector<std::wstring> const & applicationIds);
        InternalDeletedApplicationsQueryObject(InternalDeletedApplicationsQueryObject && other);

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

        __declspec(property(get=get_ApplicationIds)) std::vector<std::wstring> const &ApplicationIds;
        std::vector<std::wstring> const& get_ApplicationIds() const { return applicationIds_; }

        InternalDeletedApplicationsQueryObject const & operator= (InternalDeletedApplicationsQueryObject && other);

        FABRIC_FIELDS_01(applicationIds_)

    private:
        std::vector<std::wstring> applicationIds_;

    public:
        static constexpr auto json_fields = std::tuple{"ApplicationIds", &InternalDeletedApplicationsQueryObject::applicationIds_};
    };
}
