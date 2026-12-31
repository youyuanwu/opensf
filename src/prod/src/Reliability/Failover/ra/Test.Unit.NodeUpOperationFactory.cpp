// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricVersionInstance.h"
#include "Common/Uri.h"
#include "ServiceModel/ServicePackageIdentifier.h"
#include "ServiceModel/ServicePackageVersionInstance.h"
#include "ServiceModel/federation/NodeId.h"
#include "ServiceModel/reliability/failover/FailoverUnitIdTypes.h"
#include "Reliability/Failover/common/NodeDescription.h"
#include "Reliability/Failover/common/NodeUpMessageBody.h"

import std;
import boost.ut;
import opensf.common.formatting;
import opensf.failover.requests;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Reliability;
using namespace Common;
using namespace ServiceModel;

class NodeUpOperationFactoryTest
{
protected:
    NodeUpOperationFactoryTest() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~NodeUpOperationFactoryTest() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    class ServicePackageName
    {
	public:
        enum Enum
        {
            SP1 = 0,
            SP2 = 1,
            SP2V1 = 2,
            Invalid = 3,
        };
    };

	void AddClosedFT(FailoverUnitId const & ftId);
    void AddOpenFT(FailoverUnitId const & ftId, ServicePackageName::Enum e);

    void ValidateAnyReplicaFound(bool fmm, bool fm);

    void ValidatePackageList(
        NodeUpOperationFactory::NodeUpData const & data,
        ServicePackageName::Enum e1 = ServicePackageName::Invalid,
        ServicePackageName::Enum e2 = ServicePackageName::Invalid
        );

    void ValidateFmmPackageList(
        ServicePackageName::Enum e1 = ServicePackageName::Invalid,
        ServicePackageName::Enum e2 = ServicePackageName::Invalid
        );

    void ValidateFMPackageList(
        ServicePackageName::Enum e1 = ServicePackageName::Invalid,
        ServicePackageName::Enum e2 = ServicePackageName::Invalid
        );

    void ValidatePackage(ServicePackageName::Enum e, ServicePackageInfo const & package);

    std::pair<ServicePackageIdentifier*, ServicePackageVersionInstance*> Get(ServicePackageName::Enum e);

    ServicePackageIdentifier sp1Id_;
    ServicePackageVersionInstance sp1Instance_;
    ServicePackageIdentifier sp2Id_;
    ServicePackageVersionInstance sp2Instance_;
    ServicePackageVersionInstance sp2InstanceV1_;

    NodeUpOperationFactory factory_;

    FailoverUnitId fmFTId_;
    FailoverUnitId ft1Id_;
    FailoverUnitId ft2Id_;
};

bool NodeUpOperationFactoryTest::TestSetup()
{
	sp1Id_ = ServicePackageIdentifier(L"app1", L"pkg1");
	sp1Instance_ = ServicePackageVersionInstance(ServicePackageVersion(), 1);

	sp2Id_ = ServicePackageIdentifier(L"app2", L"pkg2");
	sp2Instance_ = ServicePackageVersionInstance(ServicePackageVersion(), 2);
    sp2InstanceV1_ = ServicePackageVersionInstance(ServicePackageVersion(), 1);

	fmFTId_ = FailoverUnitId(Reliability::Constants::FMServiceGuid);

	factory_ = std::move(NodeUpOperationFactory());
	return true;
}

bool NodeUpOperationFactoryTest::TestCleanup()
{
	return true;
}

void NodeUpOperationFactoryTest::ValidatePackageList(
    NodeUpOperationFactory::NodeUpData const & data,
    ServicePackageName::Enum e1,
    ServicePackageName::Enum e2)
{
    std::size_t count = 0;
    if (e1 != ServicePackageName::Invalid)
    {
        count++;            
    }

    if (e2 != ServicePackageName::Invalid)
    {
        count++;
    }

    auto packages = data.GetServicePackages();
    expect(count == packages.size()) << fatal;

    if (e1 != ServicePackageName::Invalid)
    {
        ValidatePackage(e1, packages[0]);
    }

    if (e2 != ServicePackageName::Invalid)
    {
        ValidatePackage(e2, packages[1]);
    }
}

void NodeUpOperationFactoryTest::ValidateFmmPackageList(
    ServicePackageName::Enum e1,
    ServicePackageName::Enum e2)
{
    ValidatePackageList(factory_.NodeUpDataForFmm, e1, e2);
}

void NodeUpOperationFactoryTest::ValidateFMPackageList(
    ServicePackageName::Enum e1,
    ServicePackageName::Enum e2)
{
    ValidatePackageList(factory_.NodeUpDataForFM, e1, e2);
}

void NodeUpOperationFactoryTest::ValidatePackage(ServicePackageName::Enum e, ServicePackageInfo const & package)
{
    auto rv = Get(e);
    ServicePackageIdentifier * spId = rv.first;
    ServicePackageVersionInstance * spInstance = rv.second;

    expect(wformatString(*spId) == wformatString(package.PackageId)) << "PackageId" << fatal;
    expect(wformatString(*spInstance) == wformatString(package.VersionInstance)) << "VersionInstance" << fatal;
}

void NodeUpOperationFactoryTest::ValidateAnyReplicaFound(bool fmm, bool fm)
{
	expect(fm == factory_.NodeUpDataForFM.AnyReplicaFound) << fatal;
	expect(fmm == factory_.NodeUpDataForFmm.AnyReplicaFound) << fatal;
}

void NodeUpOperationFactoryTest::AddClosedFT(FailoverUnitId const & ftId)
{
	factory_.AddClosedFailoverUnitFromLfumLoad(ftId);
}

std::pair<ServicePackageIdentifier*, ServicePackageVersionInstance*> NodeUpOperationFactoryTest::Get(ServicePackageName::Enum e)
{
    ServicePackageIdentifier * spId = nullptr;
    ServicePackageVersionInstance * spInstance = nullptr;

    switch (e)
    {
    case ServicePackageName::SP1:
        spId = &sp1Id_;
        spInstance = &sp1Instance_;
        break;
    case ServicePackageName::SP2:
        spId = &sp2Id_;
        spInstance = &sp2Instance_;
        break;
    case ServicePackageName::SP2V1:
        spId = &sp2Id_;
        spInstance = &sp2InstanceV1_;
        break;
    case ServicePackageName::Invalid:
    default:
        Assert::CodingError("unknown value {0}", static_cast<int>(e));
        break;
    }

    return std::make_pair(spId, spInstance);
}

void NodeUpOperationFactoryTest::AddOpenFT(FailoverUnitId const & ftId, NodeUpOperationFactoryTest::ServicePackageName::Enum e)
{
    auto rv = Get(e);
    ServicePackageIdentifier * spId = rv.first;
    ServicePackageVersionInstance * spInstance = rv.second;
        
	factory_.AddOpenFailoverUnitFromLfumLoad(ftId, *spId, *spInstance);
}

namespace Unit
{

namespace NodeUpOperationFactoryTestSuite
{
struct Cases : NodeUpOperationFactoryTest
{
    void IfLfumIsEmptyAnyReplicaFoundIsFalseForFmAndFmm();
    void ClosedFMFTImpliesReplicaFoundForFmm();
    void OpenFMFTImpliesReplicaFoundForFmm();
    void ClosedNonFMFTImpliesReplicaFoundForFMAndFmm();
    void OpenNonFMFTImpliesReplicaFoundForFMAndFmm();
    void MultipleFTsImplyReplicaFoundForFMAndFmm1();
    void MultipleFTsImplyReplicaFoundForFMAndFmm2();
    void MultipleFTsImplyReplicaFoundForFMAndFmm3();
    void MultipleFTsImplyReplicaFoundForFMAndFmm4();
    void ServicePackageListIsInitiallyEmpty();
    void FmmFTIsNotAddedToServicePackageList();
    void MultipleFTWithoutFMFTIsAdded();
    void MultipleFTWithFMFTIsAdded();
    void SameServicePackageDoesNotRepeat();
    void SameServicePackageDoesNotRepeat2();
    void LowerVersionIsUsedInServicePackage();
    void LowerVersionIsUsedInServicePackageReverseOrder();
};

void Cases::IfLfumIsEmptyAnyReplicaFoundIsFalseForFmAndFmm()
{
    ValidateAnyReplicaFound(false, false);
}

void Cases::ClosedFMFTImpliesReplicaFoundForFmm()
{
    AddClosedFT(fmFTId_);
    ValidateAnyReplicaFound(true, false);
}

void Cases::OpenFMFTImpliesReplicaFoundForFmm()
{
    AddOpenFT(fmFTId_, ServicePackageName::SP1);
    ValidateAnyReplicaFound(true, false);
}

void Cases::ClosedNonFMFTImpliesReplicaFoundForFMAndFmm()
{
    AddClosedFT(ft1Id_);
    ValidateAnyReplicaFound(true, true);
}

void Cases::OpenNonFMFTImpliesReplicaFoundForFMAndFmm()
{
    AddOpenFT(ft1Id_, ServicePackageName::SP1);
    ValidateAnyReplicaFound(true, true);
}

void Cases::MultipleFTsImplyReplicaFoundForFMAndFmm1()
{
    AddClosedFT(fmFTId_);
    AddClosedFT(ft1Id_);
    ValidateAnyReplicaFound(true, true);
}

void Cases::MultipleFTsImplyReplicaFoundForFMAndFmm2()
{
    AddOpenFT(fmFTId_, ServicePackageName::SP1);
    AddClosedFT(ft1Id_);
    ValidateAnyReplicaFound(true, true);
}

void Cases::MultipleFTsImplyReplicaFoundForFMAndFmm3()
{
    AddClosedFT(fmFTId_);
    AddOpenFT(ft1Id_, ServicePackageName::SP1);
    ValidateAnyReplicaFound(true, true);
}

void Cases::MultipleFTsImplyReplicaFoundForFMAndFmm4()
{
    AddOpenFT(fmFTId_, ServicePackageName::SP1);
    AddOpenFT(ft1Id_, ServicePackageName::SP1);
    ValidateAnyReplicaFound(true, true);
}

void Cases::ServicePackageListIsInitiallyEmpty()
{
    ValidateFmmPackageList();
    ValidateFMPackageList();
}

void Cases::FmmFTIsNotAddedToServicePackageList()
{
    AddOpenFT(fmFTId_, ServicePackageName::SP1);
    ValidateFmmPackageList();
    ValidateFMPackageList();
}

void Cases::MultipleFTWithoutFMFTIsAdded()
{
    AddOpenFT(ft1Id_, ServicePackageName::SP1);
    AddOpenFT(ft2Id_, ServicePackageName::SP2);

    ValidateFmmPackageList();
    ValidateFMPackageList(ServicePackageName::SP1, ServicePackageName::SP2);
}

void Cases::MultipleFTWithFMFTIsAdded()
{
    AddOpenFT(ft1Id_, ServicePackageName::SP1);
    AddOpenFT(fmFTId_, ServicePackageName::SP2);

    ValidateFmmPackageList();
    ValidateFMPackageList(ServicePackageName::SP1);
}

void Cases::SameServicePackageDoesNotRepeat()
{
    AddOpenFT(ft1Id_, ServicePackageName::SP1);
    AddOpenFT(ft2Id_, ServicePackageName::SP1);
    AddOpenFT(FailoverUnitId(), ServicePackageName::SP2);

    ValidateFmmPackageList();
    ValidateFMPackageList(ServicePackageName::SP1, ServicePackageName::SP2);
}

void Cases::SameServicePackageDoesNotRepeat2()
{
    AddOpenFT(ft1Id_, ServicePackageName::SP1);
    AddOpenFT(ft2Id_, ServicePackageName::SP1);

    ValidateFmmPackageList();
    ValidateFMPackageList(ServicePackageName::SP1);
}

/*
During application upgrade the version on the FTs being impacted is updated 
one at a time and not under a single transaction

This means that if the node fails while part of the FTs are updated then there 
is an inconsistency in the package version instance across all the FTs for that app

During node up, the node should report the lowest package version instance it finds

This will cause the FM to send the correct package version instance for the service package
in the node up ack which will cause all the FTs to be updated to the correct package version instance
*/
void Cases::LowerVersionIsUsedInServicePackage()
{
    AddOpenFT(ft1Id_, ServicePackageName::SP2);
    AddOpenFT(ft2Id_, ServicePackageName::SP2V1);
    ValidateFMPackageList(ServicePackageName::SP2V1);
}

void Cases::LowerVersionIsUsedInServicePackageReverseOrder()
{
    AddOpenFT(ft2Id_, ServicePackageName::SP2V1);
    AddOpenFT(ft1Id_, ServicePackageName::SP2);
    ValidateFMPackageList(ServicePackageName::SP2V1);
}

static const boost::ut::suite<"Unit/NodeUpOperationFactoryTestSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/NodeUpOperationFactoryTestSuite/IfLfumIsEmptyAnyReplicaFoundIsFalseForFmAndFmm"_test = [] { Cases().IfLfumIsEmptyAnyReplicaFoundIsFalseForFmAndFmm(); };
    "Unit/NodeUpOperationFactoryTestSuite/ClosedFMFTImpliesReplicaFoundForFmm"_test = [] { Cases().ClosedFMFTImpliesReplicaFoundForFmm(); };
    "Unit/NodeUpOperationFactoryTestSuite/OpenFMFTImpliesReplicaFoundForFmm"_test = [] { Cases().OpenFMFTImpliesReplicaFoundForFmm(); };
    "Unit/NodeUpOperationFactoryTestSuite/ClosedNonFMFTImpliesReplicaFoundForFMAndFmm"_test = [] { Cases().ClosedNonFMFTImpliesReplicaFoundForFMAndFmm(); };
    "Unit/NodeUpOperationFactoryTestSuite/OpenNonFMFTImpliesReplicaFoundForFMAndFmm"_test = [] { Cases().OpenNonFMFTImpliesReplicaFoundForFMAndFmm(); };
    "Unit/NodeUpOperationFactoryTestSuite/MultipleFTsImplyReplicaFoundForFMAndFmm1"_test = [] { Cases().MultipleFTsImplyReplicaFoundForFMAndFmm1(); };
    "Unit/NodeUpOperationFactoryTestSuite/MultipleFTsImplyReplicaFoundForFMAndFmm2"_test = [] { Cases().MultipleFTsImplyReplicaFoundForFMAndFmm2(); };
    "Unit/NodeUpOperationFactoryTestSuite/MultipleFTsImplyReplicaFoundForFMAndFmm3"_test = [] { Cases().MultipleFTsImplyReplicaFoundForFMAndFmm3(); };
    "Unit/NodeUpOperationFactoryTestSuite/MultipleFTsImplyReplicaFoundForFMAndFmm4"_test = [] { Cases().MultipleFTsImplyReplicaFoundForFMAndFmm4(); };
    "Unit/NodeUpOperationFactoryTestSuite/ServicePackageListIsInitiallyEmpty"_test = [] { Cases().ServicePackageListIsInitiallyEmpty(); };
    "Unit/NodeUpOperationFactoryTestSuite/FmmFTIsNotAddedToServicePackageList"_test = [] { Cases().FmmFTIsNotAddedToServicePackageList(); };
    "Unit/NodeUpOperationFactoryTestSuite/MultipleFTWithoutFMFTIsAdded"_test = [] { Cases().MultipleFTWithoutFMFTIsAdded(); };
    "Unit/NodeUpOperationFactoryTestSuite/MultipleFTWithFMFTIsAdded"_test = [] { Cases().MultipleFTWithFMFTIsAdded(); };
    "Unit/NodeUpOperationFactoryTestSuite/SameServicePackageDoesNotRepeat"_test = [] { Cases().SameServicePackageDoesNotRepeat(); };
    "Unit/NodeUpOperationFactoryTestSuite/SameServicePackageDoesNotRepeat2"_test = [] { Cases().SameServicePackageDoesNotRepeat2(); };
    "Unit/NodeUpOperationFactoryTestSuite/LowerVersionIsUsedInServicePackage"_test = [] { Cases().LowerVersionIsUsedInServicePackage(); };
    "Unit/NodeUpOperationFactoryTestSuite/LowerVersionIsUsedInServicePackageReverseOrder"_test = [] { Cases().LowerVersionIsUsedInServicePackageReverseOrder(); };
};
}


}
