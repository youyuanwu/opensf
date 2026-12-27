// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ErrorCode.h"
#include "Common/StringLiteral.h"
#include "ServiceModel/federation/NodeId.h"

import boost.ut;
import opensf.servicemodel.federation;

using boost::ut::expect;
using boost::ut::fatal;

    namespace ServiceModelTests
{
    using namespace std;
    using namespace Common;
    using namespace Federation;

    StringLiteral const TestSource("NodeIdGeneratorTest");

    class NodeIdGeneratorTest
    {
    };

    namespace NodeIdGeneratorTestSuite
    {
    struct Cases : NodeIdGeneratorTest
    {
        void GenerateV1NodeIdPassRoles();
        void GenerateV2NodeIdPassRoles();
        void GenerateV1NodeIdReadRoles();
        void GenerateV2NodeIdReadRoles();
        void GenerateV1NodeIdFalseFlagWithRolesFirst();
        void GenerateV1NodeIdFalseFlagWithRolesMiddle();
        void GenerateV1NodeIdFalseFlagWithRolesLast();
        void GenerateV1NodeIdFalseFlagWithNoRoles();
        void GenerateV1NodeIdTrueFlagWithRolesFirst();
        void GenerateV1NodeIdTrueFlagWithRolesMiddle();
        void GenerateV1NodeIdTrueFlagWithRolesLast();
        void GenerateV2NodeIdTrueFlagWithNoRoles();
        void GenerateV2NodeIdTrueFlagWithSingleNotMatchingRole();
        void GenerateV2NodeIdTrueFlagWithNoMatchingRoleList();
        void GenerateV3NodeIdPassRoles();
        void GenerateV3NodeIdReadRoles();
        void GenerateV3NodeIdTrueFlagWithNoRoles();
        void GenerateV3NodeIdTrueFlagWithSingleNotMatchingRole();
        void GenerateV3NodeIdTrueFlagWithNoMatchingRoleList();
        void GenerateV4NodeIdPassRoles();
        void GenerateV4NodeIdReadRoles();
        void GenerateV4NodeIdTrueFlagWithSingleNotMatchingRole();
        void GenerateV4NodeIdTrueFlagWithNoMatchingRoleList();
        void GenerateV4NodeIdPassRolesUnderscore();
        void GenerateV4NodeIdReadRolesUnderscore();
        void GenerateV4NodeIdTrueFlagWithSingleNotMatchingRoleUnderscore();
        void GenerateV4NodeIdTrueFlagWithNoMatchingRoleListUnderscore();
        void GenerateV4NodeIdPassRolesUnderscoreLast();
        void GenerateV4NodeIdPassRolesDotLast();
    };
    
#if !defined(PLATFORM_UNIX)
    void Cases::GenerateV1NodeIdPassRoles()
    {
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id, L"WorkerRole1", true, L"");
        expect(L"bfff7068c852abf91905604888ed3b" == id.ToString()) << fatal;
    }

    void Cases::GenerateV2NodeIdPassRoles()
    {
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id, L"", true, L"");
        expect(L"f900ff7068c852abf91905604888ed3b" == id.ToString()) << fatal;

        // V2 reverses the low byte of the decimal prefix (12 -> 0x30).
        expect(NodeIdGenerator::GenerateFromString(L"WorkerRole1. +12suffix", id, L"", true, L"").IsSuccess()) << fatal;
        expect(((id.IdValue.High >> 48) & 0xff) == 0x30);
    }

    void Cases::GenerateV1NodeIdReadRoles()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"WorkerRole1";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = true;
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"bfff7068c852abf91905604888ed3b" == id.ToString()) << fatal;
    }

    void Cases::GenerateV2NodeIdReadRoles()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = true;
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"f900ff7068c852abf91905604888ed3b" == id.ToString()) << fatal;
    }

    void Cases::GenerateV1NodeIdFalseFlagWithRolesFirst()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"WorkerRole1,WorkerRole2,WorkerRole3,WorkerRole4,WorkerRole5";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"bfff7068c852abf91905604888ed3b" == id.ToString()) << fatal;
    }

    void Cases::GenerateV1NodeIdFalseFlagWithRolesMiddle()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"WorkerRole3,WorkerRole2,WorkerRole1,WorkerRole4,WorkerRole5";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"bfff7068c852abf91905604888ed3b" == id.ToString()) << fatal;
    }

    void Cases::GenerateV1NodeIdFalseFlagWithRolesLast()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"WorkerRole5,WorkerRole2,WorkerRole3,WorkerRole4,WorkerRole1";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"bfff7068c852abf91905604888ed3b" == id.ToString()) << fatal;
    }

    void Cases::GenerateV1NodeIdFalseFlagWithNoRoles()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"bfff7068c852abf91905604888ed3b" == id.ToString()) << fatal;
    }

    void Cases::GenerateV1NodeIdTrueFlagWithRolesFirst()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"WorkerRole1,WorkerRole2,WorkerRole3,WorkerRole4,WorkerRole5";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = true;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"bfff7068c852abf91905604888ed3b" == id.ToString()) << fatal;
    }

    void Cases::GenerateV1NodeIdTrueFlagWithRolesMiddle()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"WorkerRole3,WorkerRole2,WorkerRole1,WorkerRole4,WorkerRole5";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = true;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"bfff7068c852abf91905604888ed3b" == id.ToString()) << fatal;
    }

    void Cases::GenerateV1NodeIdTrueFlagWithRolesLast()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"WorkerRole5,WorkerRole2,WorkerRole3,WorkerRole4,WorkerRole1";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = true;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"bfff7068c852abf91905604888ed3b" == id.ToString()) << fatal;
    }

    void Cases::GenerateV2NodeIdTrueFlagWithNoRoles()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = true;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"f900ff7068c852abf91905604888ed3b" == id.ToString()) << fatal;
    }

    void Cases::GenerateV2NodeIdTrueFlagWithSingleNotMatchingRole()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"WorkerRole2";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = true;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"f900ff7068c852abf91905604888ed3b" == id.ToString()) << fatal;
    }

    void Cases::GenerateV2NodeIdTrueFlagWithNoMatchingRoleList()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator
            = L"WorkerRole2,WorkerRole3,WorkerRole4,WorkerRole5,WorkerRole6";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = true;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"f900ff7068c852abf91905604888ed3b" == id.ToString()) << fatal;
    }
#endif

    void Cases::GenerateV3NodeIdPassRoles()
    {
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id, L"", false, L"V3");
        expect(L"9b009e10b98296decd1fb3d31b6e54df" == id.ToString()) << fatal;
    }

    void Cases::GenerateV3NodeIdReadRoles()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"V3";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"9b009e10b98296decd1fb3d31b6e54df" == id.ToString()) << fatal;
    }

    void Cases::GenerateV3NodeIdTrueFlagWithNoRoles()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"V3";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"9b009e10b98296decd1fb3d31b6e54df" == id.ToString()) << fatal;
    }

    void Cases::GenerateV3NodeIdTrueFlagWithSingleNotMatchingRole()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"WorkerRole2";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"V3";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"9b009e10b98296decd1fb3d31b6e54df" == id.ToString()) << fatal;
    }

    void Cases::GenerateV3NodeIdTrueFlagWithNoMatchingRoleList()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator
            = L"WorkerRole2,WorkerRole3,WorkerRole4,WorkerRole5,WorkerRole6";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"V3";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"9b009e10b98296decd1fb3d31b6e54df" == id.ToString()) << fatal;
    }

    void Cases::GenerateV4NodeIdPassRoles()
    {
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id, L"", false, L"V4");
        expect(L"6e2eb710b98296decd1fb3d31b6e54df" == id.ToString()) << fatal;
    }

    void Cases::GenerateV4NodeIdReadRoles()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"V4";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"6e2eb710b98296decd1fb3d31b6e54df" == id.ToString()) << fatal;
    }

    void Cases::GenerateV4NodeIdTrueFlagWithSingleNotMatchingRole()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"WorkerRole2";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"V4";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"6e2eb710b98296decd1fb3d31b6e54df" == id.ToString()) << fatal;
    }

    void Cases::GenerateV4NodeIdTrueFlagWithNoMatchingRoleList()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator
            = L"WorkerRole2,WorkerRole3,WorkerRole4,WorkerRole5,WorkerRole6";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"V4";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.0", id);
        expect(L"6e2eb710b98296decd1fb3d31b6e54df" == id.ToString()) << fatal;
    }

    void Cases::GenerateV4NodeIdPassRolesUnderscore()
    {
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1_0", id, L"", false, L"V4");
        expect(L"6e2eb7445e338be080e51e68e21cba18" == id.ToString()) << fatal;
    }

    void Cases::GenerateV4NodeIdReadRolesUnderscore()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"V4";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1_0", id);
        expect(L"6e2eb7445e338be080e51e68e21cba18" == id.ToString()) << fatal;
    }

    void Cases::GenerateV4NodeIdTrueFlagWithSingleNotMatchingRoleUnderscore()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator = L"WorkerRole2";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"V4";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1_0", id);
        expect(L"6e2eb7445e338be080e51e68e21cba18" == id.ToString()) << fatal;
    }

    void Cases::GenerateV4NodeIdTrueFlagWithNoMatchingRoleListUnderscore()
    {
        ServiceModel::ServiceModelConfig::GetConfig().NodeNamePrefixesForV1Generator
            = L"WorkerRole2,WorkerRole3,WorkerRole4,WorkerRole5,WorkerRole6";
        ServiceModel::ServiceModelConfig::GetConfig().UseV2NodeIdGenerator = false;
        ServiceModel::ServiceModelConfig::GetConfig().NodeIdGeneratorVersion = L"V4";
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1_0", id);
        expect(L"6e2eb7445e338be080e51e68e21cba18" == id.ToString()) << fatal;
    }

    void Cases::GenerateV4NodeIdPassRolesUnderscoreLast()
    {
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1.789_0", id, L"", false, L"V4");
        expect(L"2afe22c982a406cb89635cde5e1d9e34" == id.ToString()) << fatal;
    }

    void Cases::GenerateV4NodeIdPassRolesDotLast()
    {
        NodeId id;
        NodeIdGenerator::GenerateFromString(L"WorkerRole1_789.0", id, L"", false, L"V4");
        expect(L"43e063a71a23020814387721b1699bd3" == id.ToString()) << fatal;
    }

    static const boost::ut::suite<"NodeIdGeneratorTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
#if !defined(PLATFORM_UNIX)
        "NodeIdGeneratorTestSuite/GenerateV1NodeIdPassRoles"_test = [] { Cases().GenerateV1NodeIdPassRoles(); };
        "NodeIdGeneratorTestSuite/GenerateV2NodeIdPassRoles"_test = [] { Cases().GenerateV2NodeIdPassRoles(); };
        "NodeIdGeneratorTestSuite/GenerateV1NodeIdReadRoles"_test = [] { Cases().GenerateV1NodeIdReadRoles(); };
        "NodeIdGeneratorTestSuite/GenerateV2NodeIdReadRoles"_test = [] { Cases().GenerateV2NodeIdReadRoles(); };
        "NodeIdGeneratorTestSuite/GenerateV1NodeIdFalseFlagWithRolesFirst"_test = [] { Cases().GenerateV1NodeIdFalseFlagWithRolesFirst(); };
        "NodeIdGeneratorTestSuite/GenerateV1NodeIdFalseFlagWithRolesMiddle"_test = [] { Cases().GenerateV1NodeIdFalseFlagWithRolesMiddle(); };
        "NodeIdGeneratorTestSuite/GenerateV1NodeIdFalseFlagWithRolesLast"_test = [] { Cases().GenerateV1NodeIdFalseFlagWithRolesLast(); };
        "NodeIdGeneratorTestSuite/GenerateV1NodeIdFalseFlagWithNoRoles"_test = [] { Cases().GenerateV1NodeIdFalseFlagWithNoRoles(); };
        "NodeIdGeneratorTestSuite/GenerateV1NodeIdTrueFlagWithRolesFirst"_test = [] { Cases().GenerateV1NodeIdTrueFlagWithRolesFirst(); };
        "NodeIdGeneratorTestSuite/GenerateV1NodeIdTrueFlagWithRolesMiddle"_test = [] { Cases().GenerateV1NodeIdTrueFlagWithRolesMiddle(); };
        "NodeIdGeneratorTestSuite/GenerateV1NodeIdTrueFlagWithRolesLast"_test = [] { Cases().GenerateV1NodeIdTrueFlagWithRolesLast(); };
        "NodeIdGeneratorTestSuite/GenerateV2NodeIdTrueFlagWithNoRoles"_test = [] { Cases().GenerateV2NodeIdTrueFlagWithNoRoles(); };
        "NodeIdGeneratorTestSuite/GenerateV2NodeIdTrueFlagWithSingleNotMatchingRole"_test = [] { Cases().GenerateV2NodeIdTrueFlagWithSingleNotMatchingRole(); };
        "NodeIdGeneratorTestSuite/GenerateV2NodeIdTrueFlagWithNoMatchingRoleList"_test = [] { Cases().GenerateV2NodeIdTrueFlagWithNoMatchingRoleList(); };
#endif
        "NodeIdGeneratorTestSuite/GenerateV3NodeIdPassRoles"_test = [] { Cases().GenerateV3NodeIdPassRoles(); };
        "NodeIdGeneratorTestSuite/GenerateV3NodeIdReadRoles"_test = [] { Cases().GenerateV3NodeIdReadRoles(); };
        "NodeIdGeneratorTestSuite/GenerateV3NodeIdTrueFlagWithNoRoles"_test = [] { Cases().GenerateV3NodeIdTrueFlagWithNoRoles(); };
        "NodeIdGeneratorTestSuite/GenerateV3NodeIdTrueFlagWithSingleNotMatchingRole"_test = [] { Cases().GenerateV3NodeIdTrueFlagWithSingleNotMatchingRole(); };
        "NodeIdGeneratorTestSuite/GenerateV3NodeIdTrueFlagWithNoMatchingRoleList"_test = [] { Cases().GenerateV3NodeIdTrueFlagWithNoMatchingRoleList(); };
        "NodeIdGeneratorTestSuite/GenerateV4NodeIdPassRoles"_test = [] { Cases().GenerateV4NodeIdPassRoles(); };
        "NodeIdGeneratorTestSuite/GenerateV4NodeIdReadRoles"_test = [] { Cases().GenerateV4NodeIdReadRoles(); };
        "NodeIdGeneratorTestSuite/GenerateV4NodeIdTrueFlagWithSingleNotMatchingRole"_test = [] { Cases().GenerateV4NodeIdTrueFlagWithSingleNotMatchingRole(); };
        "NodeIdGeneratorTestSuite/GenerateV4NodeIdTrueFlagWithNoMatchingRoleList"_test = [] { Cases().GenerateV4NodeIdTrueFlagWithNoMatchingRoleList(); };
        "NodeIdGeneratorTestSuite/GenerateV4NodeIdPassRolesUnderscore"_test = [] { Cases().GenerateV4NodeIdPassRolesUnderscore(); };
        "NodeIdGeneratorTestSuite/GenerateV4NodeIdReadRolesUnderscore"_test = [] { Cases().GenerateV4NodeIdReadRolesUnderscore(); };
        "NodeIdGeneratorTestSuite/GenerateV4NodeIdTrueFlagWithSingleNotMatchingRoleUnderscore"_test = [] { Cases().GenerateV4NodeIdTrueFlagWithSingleNotMatchingRoleUnderscore(); };
        "NodeIdGeneratorTestSuite/GenerateV4NodeIdTrueFlagWithNoMatchingRoleListUnderscore"_test = [] { Cases().GenerateV4NodeIdTrueFlagWithNoMatchingRoleListUnderscore(); };
        "NodeIdGeneratorTestSuite/GenerateV4NodeIdPassRolesUnderscoreLast"_test = [] { Cases().GenerateV4NodeIdPassRolesUnderscoreLast(); };
        "NodeIdGeneratorTestSuite/GenerateV4NodeIdPassRolesDotLast"_test = [] { Cases().GenerateV4NodeIdPassRolesDotLast(); };
    };
    }
}
