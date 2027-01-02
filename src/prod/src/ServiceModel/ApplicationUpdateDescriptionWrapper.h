// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class ApplicationUpdateDescriptionWrapper : public Serialization::FabricSerializable
    {
    public:
        ApplicationUpdateDescriptionWrapper();

        ApplicationUpdateDescriptionWrapper(ApplicationUpdateDescriptionWrapper const &);

        ApplicationUpdateDescriptionWrapper(
            std::wstring const &appName,
            bool removeApplicationCapacity,
            unsigned int mimimumScaleoutCount,
            unsigned int maximumNodes,
            std::vector<Reliability::ApplicationMetricDescription> const & metrics);

        ~ApplicationUpdateDescriptionWrapper() {};

        Common::ErrorCode FromPublicApi(
            /* [in] */ FABRIC_APPLICATION_UPDATE_DESCRIPTION const &appUpdateDesc);

        __declspec(property(get = get_UpdateMinimumNodes)) bool UpdateMinimumNodes;
        __declspec(property(get = get_UpdateMaximumNodes)) bool UpdateMaximumNodes;
        __declspec(property(get = get_UpdateMetrics)) bool UpdateMetrics;

        __declspec(property(get = get_AppName)) std::wstring const &ApplicationName;
        __declspec(property(get = get_RemoveApplicationCapacity)) bool RemoveApplicationCapacity;
        __declspec(property(get = get_MinimumNodes)) unsigned int MinimumNodes;
        __declspec(property(get = get_MaximumNodes)) unsigned int MaximumNodes;
        __declspec(property(get = get_Metrics)) std::vector<Reliability::ApplicationMetricDescription> const &Metrics;

        bool get_UpdateMinimumNodes() const { return (flags_ & FABRIC_APPLICATION_UPDATE_DESCRIPTION_FLAGS::FABRIC_APPLICATION_UPDATE_DESCRIPTION_FLAGS_MINNODES) != 0; }
        bool get_UpdateMaximumNodes() const { return (flags_ & FABRIC_APPLICATION_UPDATE_DESCRIPTION_FLAGS::FABRIC_APPLICATION_UPDATE_DESCRIPTION_FLAGS_MAXNODES) != 0; }
        bool get_UpdateMetrics() const { return (flags_ & FABRIC_APPLICATION_UPDATE_DESCRIPTION_FLAGS::FABRIC_APPLICATION_UPDATE_DESCRIPTION_FLAGS_METRICS) != 0; }

        std::wstring const& get_AppName() const { return applicationName_; }
        bool get_RemoveApplicationCapacity() const { return removeApplicationCapacity_; }
        unsigned int get_MinimumNodes() const { return minimumNodes_; }
        unsigned int get_MaximumNodes() const { return maximumNodes_; }
        std::vector<Reliability::ApplicationMetricDescription> const& get_Metrics() const { return metrics_; };

        bool TryValidate(/* [out] */ std::wstring & validationErrorMessage) const;

        FABRIC_FIELDS_06(flags_, applicationName_, removeApplicationCapacity_, minimumNodes_, maximumNodes_, metrics_)

    private:
        std::int32_t flags_;
        std::wstring applicationName_;
        bool removeApplicationCapacity_;
        unsigned int maximumNodes_;
        unsigned int minimumNodes_;
        std::vector<Reliability::ApplicationMetricDescription> metrics_;

    public:
        static constexpr auto json_fields = std::tuple{
            "ApplicationName", &ApplicationUpdateDescriptionWrapper::applicationName_,
            "RemoveApplicationCapacity", &ApplicationUpdateDescriptionWrapper::removeApplicationCapacity_,
            "MinimumNodes", Common::JsonWireMember<&ApplicationUpdateDescriptionWrapper::minimumNodes_>{},
            "MaximumNodes", Common::JsonWireMember<&ApplicationUpdateDescriptionWrapper::maximumNodes_>{},
            "ApplicationMetrics", &ApplicationUpdateDescriptionWrapper::metrics_};
    };
}
