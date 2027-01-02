// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class DeleteNetworkDescription 
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
    public:
        DeleteNetworkDescription();

        DeleteNetworkDescription(std::wstring const & networkName);

        DeleteNetworkDescription(DeleteNetworkDescription const & otherDeleteNetworkDescription);

        ~DeleteNetworkDescription() {};       

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_DELETE_NETWORK_DESCRIPTION const & deleteDescription);

        __declspec(property(get = get_NetworkName)) std::wstring const &NetworkName;

        std::wstring const& get_NetworkName() const { return networkName_; }

        FABRIC_FIELDS_01(networkName_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    protected:
        std::wstring networkName_;

    public:
        static constexpr auto json_fields = std::tuple{
            "NetworkName", &DeleteNetworkDescription::networkName_};
    };
}
