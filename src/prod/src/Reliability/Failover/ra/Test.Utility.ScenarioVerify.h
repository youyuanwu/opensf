// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Test.Utility.Verify.h"

namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest
{
    template<typename T>
    void Verify::Compare(std::wstring const & expected, T const & actual, std::wstring const & msg)
    {
        Compare(expected, actual, StateManagement::ReadContext(), msg);
    }

    template<typename T>
    void Verify::Compare(std::wstring const & expected, T const & actual, StateManagement::ReadContext const & context, std::wstring const & msg)
    {
        T expectedObj = StateManagement::Reader::ReadHelper<T>(expected, context);
        Compare(expectedObj, actual, msg);
    }

    template<>
    struct Verify::comparer_traits < Reliability::LoadBalancingComponent::LoadOrMoveCostDescription >
    {
        static void Compare(Reliability::LoadBalancingComponent::LoadOrMoveCostDescription const & expected, Reliability::LoadBalancingComponent::LoadOrMoveCostDescription const & actual, std::wstring const &)
        {
            Verify::AreEqualLogOnError(expected.FailoverUnitId, actual.FailoverUnitId, L"FT id does not match");
            Verify::AreEqualLogOnError(expected.IsStateful, actual.IsStateful, L"IsStateful does not match");
            Verify::AreEqualLogOnError(expected.ServiceName, actual.ServiceName, L"Service name does not match");
            if (expected.IsStateful)
            {
                Vector<Reliability::LoadBalancingComponent::LoadMetricStats>(actual.PrimaryEntries, expected.PrimaryEntries);
            }
            Vector<Reliability::LoadBalancingComponent::LoadMetricStats>(actual.SecondaryEntries, expected.SecondaryEntries);
            Map<Federation::NodeId, Reliability::LoadBalancingComponent::LoadMetricStats>(actual.SecondaryEntriesMap, expected.SecondaryEntriesMap);
        }
    };

    template<>
    struct Verify::comparer_traits < Reliability::ReportLoadMessageBody >
    {
        static void Compare(Reliability::ReportLoadMessageBody const & expected, Reliability::ReportLoadMessageBody const & actual, std::wstring const & msg)
        {
            auto expectedLoads = expected.Reports;
            auto actualLoads = actual.Reports;

            Verify::AreEqualLogOnError(expectedLoads.size(), actualLoads.size(), L"Reports size does not match");

            auto sortReportLoad = [](Reliability::LoadBalancingComponent::LoadOrMoveCostDescription a, Reliability::LoadBalancingComponent::LoadOrMoveCostDescription b) {
                return a.FailoverUnitId < b.FailoverUnitId;
            };
            std::sort(expectedLoads.begin(), expectedLoads.end(), sortReportLoad);
            std::sort(actualLoads.begin(), actualLoads.end(), sortReportLoad);

            auto itActual = actualLoads.begin();
            for (auto itExpected = expectedLoads.begin(); itExpected != expectedLoads.end(); ++itExpected, ++itActual)
            {
                comparer_traits<Reliability::LoadBalancingComponent::LoadOrMoveCostDescription>::Compare(*itExpected, *itActual, msg);
            }
        }
    };

    template<>
    struct Verify::comparer_traits < ServiceModel::QueryResult >
    {
        static void Compare(ServiceModel::QueryResult const & expectedR, ServiceModel::QueryResult const & actualR, std::wstring const &)
        {
            ServiceModel::QueryResult & expected = const_cast<ServiceModel::QueryResult &>(expectedR);
            ServiceModel::QueryResult & actual = const_cast<ServiceModel::QueryResult &>(actualR);
            Verify::AreEqualLogOnError(Common::wformatString(expected.QueryProcessingError), Common::wformatString(actual.QueryProcessingError), L"QueryResult: Common::ErrorCode");

            if (!expected.QueryProcessingError.IsSuccess())
            {
                return;
            }

            Verify::AreEqualLogOnError(Common::wformatString(static_cast<int>(expected.ResultKind)), Common::wformatString(static_cast<int>(actual.ResultKind)), L"QueryResult: Kind");
            if (expected.ResultKind != actual.ResultKind)
            {
                return;
            }

            ServiceModel::QueryResultListWrapperBase const & innerExpected = expected.Test_GetResultWrapperBase();
            ServiceModel::QueryResultListWrapperBase const & innerActual = actual.Test_GetResultWrapperBase();
            Verify::AreEqualLogOnError(Common::wformatString(static_cast<int>(innerExpected.ResultKind)), Common::wformatString(static_cast<int>(innerActual.ResultKind)), L"QueryResult:: Inner Result Kind");
            if (innerExpected.ResultKind != innerActual.ResultKind)
            {
                return;
            }

            switch (innerExpected.ResultKind)
            {
            case ServiceModel::QueryResultHelpers::DeployedServiceReplica:
                CompareListInner<ServiceModel::DeployedServiceReplicaQueryResult>(expected, actual);
                break;

            case ServiceModel::QueryResultHelpers::DeployedServiceReplicaDetail:
                CompareValueInner<ServiceModel::DeployedServiceReplicaDetailQueryResult>(expected, actual);
                break;

            default:
                Verify::Fail(Common::wformatString("Unknown type {0}", static_cast<int>(innerExpected.ResultKind)));
                break;
            };
        }

    private:
        template<typename InnerT>
        static void CompareListInner(ServiceModel::QueryResult & expected, ServiceModel::QueryResult & actual)
        {
            std::vector<InnerT> expectedItems, actualItems;

            expected.MoveList(expectedItems);
            actual.MoveList(actualItems);
            Verify::AreEqualLogOnError(expectedItems.size(), actualItems.size(), L"Item Size");

            if (expectedItems.size() != actualItems.size())
            {
                return;
            }

            for (size_t i = 0; i < actualItems.size(); i++)
            {
                Verify::AreEqualLogOnError(Common::wformatString(expectedItems[i]), Common::wformatString(actualItems[i]), Common::wformatString("Item at {0}", i));
            }
        }

        template<typename InnerT>
        static void CompareValueInner(ServiceModel::QueryResult & expected, ServiceModel::QueryResult & actual)
        {
            InnerT expectedValue, actualValue;

            expected.MoveItem(expectedValue);
            actual.MoveItem(actualValue);

            Verify::AreEqualLogOnError(Common::wformatString(expectedValue), Common::wformatString(actualValue), L"QueryResult::Item Value");
        }
    };

    template<>
    struct Verify::comparer_traits < ServiceModel::HealthReport >
    {
        static void Compare(ServiceModel::HealthReport const & expected, ServiceModel::HealthReport const & actual, std::wstring const &)
        {
            CompareAttributeList(expected.AttributeInfo.Attributes, actual.AttributeInfo.Attributes);

            Verify::AreEqualLogOnError(expected.Description, actual.Description, L"HealthReport: Description");
            Verify::AreEqualLogOnError(expected.Property, actual.Property, L"HealthReport: Property");
            Verify::AreEqualLogOnError(expected.Kind, actual.Kind, L"HealthReport: Kind");
            Verify::AreEqualLogOnError(expected.EntityPropertyId, actual.EntityPropertyId, L"HealthReport: EntityPropertyId");
            Verify::AreEqualLogOnError(expected.State, actual.State, L"HealthReport: State");
            Verify::AreEqualLogOnError(expected.SourceId, actual.SourceId, L"HealthReport: SourceID");
        }

    private:
        static void CompareAttributeList(
            std::map<std::wstring, std::wstring> const & expected,
            std::map<std::wstring, std::wstring> const & actual)
        {
            // Verify Attribute List
            Verify::AreEqualLogOnError(expected.size(), actual.size(), L"HealthReport: Attribute count");

            if (!expected.empty())
            {
                Verify::AreEqualLogOnError(2, expected.size(), L"HealthReport: expected 2 items - node id and node instance");
                CompareAttribute(expected, actual, ServiceModel::HealthAttributeNames::NodeId);
                CompareAttribute(expected, actual, ServiceModel::HealthAttributeNames::NodeInstanceId);
            }
        }

        static void CompareAttribute(
            std::map<std::wstring, std::wstring> const & expected,
            std::map<std::wstring, std::wstring> const & actual,
            std::wstring const & keyName)
        {
            auto expectedValue = expected.find(keyName)->second;
            auto actualValue = actual.find(keyName)->second;
            Verify::AreEqualLogOnError(
                expectedValue,
                actualValue,
                Common::wformatString("HealthReport: Attribute {0} did not match", keyName));
        }
    };
}
