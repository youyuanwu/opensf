// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Naming
{
    class NameData : public Serialization::FabricSerializable
    {
    public: 
        NameData() 
            : serviceState_(UserServiceState::Invalid)
            , propertiesVersion_(0)
        { 
        }      

        NameData(
            UserServiceState::Enum userServiceState,
            std::int64_t propertiesVersion)
          : serviceState_(userServiceState)
          , propertiesVersion_(propertiesVersion)
        {
        }

        __declspec(property(get=get_ServiceState,put=put_ServiceState)) Naming::UserServiceState::Enum ServiceState;
        inline UserServiceState::Enum get_ServiceState() const { return serviceState_; }
        inline void put_ServiceState(UserServiceState::Enum value) { serviceState_ = value; }

        __declspec(property(get=get_PropertiesVersion)) std::int64_t PropertiesVersion;
        inline std::int64_t get_PropertiesVersion() const { return propertiesVersion_; }

        void IncrementPropertiesVersion() { ++propertiesVersion_; }

        FABRIC_FIELDS_02(serviceState_, propertiesVersion_);

    private:        
        UserServiceState::Enum serviceState_;
        std::int64_t propertiesVersion_;
    };
}
