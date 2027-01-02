// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class ServiceFromTemplateDescription : 
        public Serialization::FabricSerializable
    {
    public:
        ServiceFromTemplateDescription();
        
        ServiceFromTemplateDescription(
            Common::NamingUri const & applicationName,
            Common::NamingUri const & serviceName,
			std::wstring const & serviceDnsName,
            std::wstring const & serviceTypeName,
            ServicePackageActivationMode::Enum servicePackageActivationMode,
            std::vector<std::byte> const & initializationData);
        
        ServiceFromTemplateDescription(ServiceGroupFromTemplateDescription const & svcGroupFromTemplateDesc);

        ServiceFromTemplateDescription(ServiceFromTemplateDescription const & other);

        ServiceFromTemplateDescription operator=(ServiceFromTemplateDescription const & other);

        Common::ErrorCode FromPublicApi(FABRIC_SERVICE_FROM_TEMPLATE_DESCRIPTION const & svcFromTemplateDesc);

        Common::ErrorCode FromPublicApi(
            FABRIC_URI appName, 
            FABRIC_URI serviceName,
            wchar_t const * serviceTypeName,
            std::uint32_t initializationDataSize,
            unsigned char *initializationData);

        __declspec(property(get = get_ApplicationName)) Common::NamingUri const & ApplicationName;
        Common::NamingUri const & get_ApplicationName() const { return applicationName_; }
        
        __declspec(property(get=get_ServiceName)) Common::NamingUri const & ServiceName;
        Common::NamingUri const & get_ServiceName() const { return serviceName_; }

		__declspec(property(get = get_ServiceDnsName)) std::wstring const & ServiceDnsName;
		std::wstring const & get_ServiceDnsName() const { return serviceDnsName_; }

        __declspec(property(get = get_ServiceTypeName)) std::wstring const & ServiceTypeName;
        std::wstring const & get_ServiceTypeName() const { return serviceTypeName_; }

        __declspec(property(get = get_ServicePackageActivationMode)) ServicePackageActivationMode::Enum ServicePackageActivationMode;
        ServicePackageActivationMode::Enum get_ServicePackageActivationMode() const { return servicePackageActivationMode_; }

        __declspec(property(get = get_InitializationData)) std::vector<std::byte> const & InitializationData;
        std::vector<std::byte> const & get_InitializationData() const { return initializationData_; }

        void WriteTo(/* [in] */ Common::TextWriter&, Common::FormatOptions const &) const;

        FABRIC_FIELDS_06(applicationName_, serviceName_, serviceTypeName_, servicePackageActivationMode_, initializationData_, serviceDnsName_);

    private:
        Common::ErrorCode FromPublicApiInternal(
            FABRIC_URI appName,
            FABRIC_URI serviceName,
			wchar_t const * serviceDnsName,
            wchar_t const * serviceTypeName,
            FABRIC_SERVICE_PACKAGE_ACTIVATION_MODE servicePackageActivationMode,
            std::uint32_t initializationDataSize,
            unsigned char *initializationData);

        Common::NamingUri applicationName_;
        Common::NamingUri serviceName_;
		std::wstring serviceDnsName_;
        std::wstring serviceTypeName_;
        ServicePackageActivationMode::Enum servicePackageActivationMode_;
        std::vector<std::byte> initializationData_;

    public:
        static constexpr auto json_fields = std::tuple{
            "ApplicationName", Common::JsonWireMember<&ServiceFromTemplateDescription::applicationName_>{},
            "ServiceName", Common::JsonWireMember<&ServiceFromTemplateDescription::serviceName_>{},
            "ServiceTypeName", &ServiceFromTemplateDescription::serviceTypeName_,
            "InitializationData", Common::JsonWireMember<&ServiceFromTemplateDescription::initializationData_>{},
            "ServicePackageActivationMode", Common::JsonWireMember<&ServiceFromTemplateDescription::servicePackageActivationMode_>{},
            "ServiceDnsName", &ServiceFromTemplateDescription::serviceDnsName_};
    };
}
