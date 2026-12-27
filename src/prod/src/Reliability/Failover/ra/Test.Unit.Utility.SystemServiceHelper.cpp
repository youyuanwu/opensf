// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ReaderTypes.h"
#include "Utility.SystemServiceHelper.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace std;
using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace ReconfigurationAgentComponent;
using namespace ReliabilityUnitTest;
using namespace ServiceModel;
using namespace Utility2;

namespace
{
    ServiceDescription GetFMServiceDescription()
    {
        return StateManagement::Default::GetInstance().FM_STContext.SD;
    }

    ServiceDescription GetAdHocServiceDescription()
    {
        return StateManagement::Default::GetInstance().ASP1_STContext.SD;
    }

    ServiceDescription GetUserServiceDescription()
    {
        return StateManagement::Default::GetInstance().SP2_SP2_STContext.SD;
    }

    ServiceDescription GetRMServiceDescription()
    {
        return StateManagement::Default::GetInstance().RM_STContext.SD;
    }

    FailoverUnitDescription GetFMFTDescription()
    {        
        return StateManagement::Default::GetInstance().FmFTContext.GetFailoverUnitDescription();
    }

    FailoverUnitDescription GetRMFTDescription()
    {
        return StateManagement::Default::GetInstance().RM_FTContext.GetFailoverUnitDescription();
    }

    FailoverUnitDescription GetOtherFTDescription()
    {
        return FailoverUnitDescription(
            FailoverUnitId(),
            ConsistencyUnitDescription(ConsistencyUnitId()));
    }
}

class TestSystemServiceHelper
{
protected:
    void TestHelper(
        FailoverUnitDescription const & ftDesc,
        ServiceDescription const & serviceDesc,
        SystemServiceHelper::HostType::Enum expectedHostType,
        SystemServiceHelper::ServiceType::Enum expectedServiceType)
    {
        expect(expectedHostType == Utility2::SystemServiceHelper::GetHostType(ftDesc, serviceDesc.ApplicationName)) << fatal;
        expect(expectedServiceType == Utility2::SystemServiceHelper::GetServiceType(serviceDesc.Name)) << fatal;
    }
};

namespace Unit
{

namespace TestSystemServiceHelperSuite
{
struct Cases : TestSystemServiceHelper
{
    void FMService();
    void AdHocService();
    void RMService();
    void UserService();
};

void Cases::FMService()
{
    TestHelper(
        GetFMFTDescription(),
        GetFMServiceDescription(),
        SystemServiceHelper::HostType::Fabric,
        SystemServiceHelper::ServiceType::System);
}

void Cases::AdHocService()
{
    TestHelper(
        GetOtherFTDescription(),
        GetAdHocServiceDescription(),
        SystemServiceHelper::HostType::AdHoc,
        SystemServiceHelper::ServiceType::User);
}

void Cases::RMService()
{
    TestHelper(
        GetRMFTDescription(),
        GetRMServiceDescription(),
        SystemServiceHelper::HostType::Managed,
        SystemServiceHelper::ServiceType::System);
}

void Cases::UserService()
{
    TestHelper(
        GetOtherFTDescription(),
        GetUserServiceDescription(),
        SystemServiceHelper::HostType::Managed,
        SystemServiceHelper::ServiceType::User);
}

static const boost::ut::suite<"Unit/TestSystemServiceHelperSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestSystemServiceHelperSuite/FMService"_test = [] { Cases().FMService(); };
    "Unit/TestSystemServiceHelperSuite/AdHocService"_test = [] { Cases().AdHocService(); };
    "Unit/TestSystemServiceHelperSuite/RMService"_test = [] { Cases().RMService(); };
    "Unit/TestSystemServiceHelperSuite/UserService"_test = [] { Cases().UserService(); };
};
}


}
