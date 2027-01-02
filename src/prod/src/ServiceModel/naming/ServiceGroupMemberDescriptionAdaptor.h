// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class ServiceGroupMemberDescriptionAdaptor
    {
    public:

        std::wstring const& getServiceName () {return serviceName_;}
        std::wstring const& getServiceTypeName () {return serviceTypeName_;}
        Common::ByteBuffer const& getInitializationData () {return initializationData_;}
        std::vector<Reliability::ServiceLoadMetricDescription> getMetrics () {return metrics_;}
        void setServiceName (std::wstring serviceName) {serviceName_ = serviceName;}
        void setServiceTypeName (std::wstring serviceTypeName) {serviceTypeName_ = serviceTypeName;}
        void setInitializationData (Common::ByteBuffer initializationData) {initializationData_ = initializationData;}
        void setMetrics (std::vector<Reliability::ServiceLoadMetricDescription> const& metrics) {metrics_ = metrics;}

        ServiceGroupMemberDescriptionAdaptor () {}
        ServiceGroupMemberDescriptionAdaptor(const ServiceGroupMemberDescriptionAdaptor &obj);
        ServiceGroupMemberDescriptionAdaptor& operator=(const ServiceGroupMemberDescriptionAdaptor& obj);

    private:
        std::wstring serviceName_;
        std::wstring serviceTypeName_;
        Common::ByteBuffer initializationData_;
        std::vector<Reliability::ServiceLoadMetricDescription> metrics_;

    public:
        static constexpr auto json_fields = std::tuple{
            "ServiceName", &ServiceGroupMemberDescriptionAdaptor::serviceName_,
            "ServiceTypeName", &ServiceGroupMemberDescriptionAdaptor::serviceTypeName_,
            "InitializationData", Common::JsonWireMember<&ServiceGroupMemberDescriptionAdaptor::initializationData_>{},
            "ServiceLoadMetrics", &ServiceGroupMemberDescriptionAdaptor::metrics_};
    };
}
