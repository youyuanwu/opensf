// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class ApplicationLoadInformationQueryResult
      : public Serialization::FabricSerializable
    {
    public:
        ApplicationLoadInformationQueryResult();

        ApplicationLoadInformationQueryResult(
            std::wstring const & applicationName,
            unsigned int minimumNodes,
            unsigned int maximumNodes,
            unsigned int nodeNodes,
            std::vector<ServiceModel::ApplicationLoadMetricInformation> && applicationLoadMetricInformation);

        ApplicationLoadInformationQueryResult(ApplicationLoadInformationQueryResult const & other);
        ApplicationLoadInformationQueryResult(ApplicationLoadInformationQueryResult && other);

        ApplicationLoadInformationQueryResult const & operator = (ApplicationLoadInformationQueryResult const & other);
        ApplicationLoadInformationQueryResult const & operator = (ApplicationLoadInformationQueryResult && other);

        __declspec(property(get=get_ApplicationName, put=put_ApplicationName)) std::wstring const& ApplicationName;
        std::wstring const& get_ApplicationName() const { return applicationName_; }
        void put_ApplicationName(std::wstring const& applicationName) { applicationName_ = applicationName; }

        __declspec(property(get = get_MinimumNodes, put = put_MinimumNodes)) unsigned int MinimumNodes;
        unsigned int get_MinimumNodes() const { return minimumNodes_; }
        void put_MinimumNodes(unsigned int minimumNodes) { minimumNodes_ = minimumNodes; }

        __declspec(property(get = get_MaximumNodes, put = put_MaximumNodes)) unsigned int MaximumNodes;
        unsigned int get_MaximumNodes() const { return maximumNodes_; }
        void put_MaximumNodes(unsigned int maximumNodes) { maximumNodes_ = maximumNodes; }

        __declspec(property(get = get_NodeCount, put = put_NodeCount)) unsigned int NodeCount;
        unsigned int get_NodeCount() const { return nodeCount_; }
        void put_NodeCount(unsigned int nodeCount) { nodeCount_ = nodeCount; }

        __declspec(property(get=get_ApplicationLoadMetricInformation, put=put_ApplicationLoadMetricInformation)) std::vector<ServiceModel::ApplicationLoadMetricInformation> & ApplicationLoadMetricInformation;
        std::vector<ServiceModel::ApplicationLoadMetricInformation> & get_ApplicationLoadMetricInformation() { return applicationLoadMetricInformation_; }
        void put_ApplicationLoadMetricInformation(std::vector<ServiceModel::ApplicationLoadMetricInformation> && applicationLoadMetricInformation) { applicationLoadMetricInformation_ = move(applicationLoadMetricInformation); }

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_APPLICATION_LOAD_INFORMATION & publicApplicationQueryResult) const ;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_APPLICATION_LOAD_INFORMATION const& publicApplicationQueryResult);

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        FABRIC_FIELDS_05(
            applicationName_,
            minimumNodes_,
            maximumNodes_,
            nodeCount_,
            applicationLoadMetricInformation_)

    private:

        std::wstring applicationName_;
        unsigned int minimumNodes_;
        unsigned int maximumNodes_;
        unsigned int nodeCount_;
        std::vector<ServiceModel::ApplicationLoadMetricInformation> applicationLoadMetricInformation_;

    public:
        static constexpr auto json_fields = std::tuple{
            "ApplicationName", &ApplicationLoadInformationQueryResult::applicationName_,
            "MinimumNodes", Common::JsonWireMember<&ApplicationLoadInformationQueryResult::minimumNodes_>{},
            "MaximumNodes", Common::JsonWireMember<&ApplicationLoadInformationQueryResult::maximumNodes_>{},
            "NodeCount", Common::JsonWireMember<&ApplicationLoadInformationQueryResult::nodeCount_>{},
            "ApplicationLoadMetricInformation", &ApplicationLoadInformationQueryResult::applicationLoadMetricInformation_};
    };

}
