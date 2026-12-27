// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentConfig.h"
#include "ServiceModel/federation/NodeId.h"
#include "Federation/FederationConfig.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace FederationUnitTests
{
    using Common::TimeSpan;
    using namespace Federation;

    
    class FederationConfigTests
    {
    };

    namespace FederationConfigTestsSuite
    {
    struct Cases : FederationConfigTests
    {
        void SmokeFederationConfig();
        void ResetConfig();
    };

    void Cases::SmokeFederationConfig()
    {
        FederationConfig::Test_Reset();
        FederationConfig & federationConfig = FederationConfig::GetConfig();

        expect(2 == federationConfig.NeighborhoodSize) << fatal;
        expect(TimeSpan::FromSeconds(15.3) == federationConfig.MessageTimeout) << fatal;
            
        // Change some of the values in memory        
        federationConfig.NeighborhoodSize = 4;
            
        FederationConfig & federationConfig2 = FederationConfig::GetConfig();
        expect(4 == federationConfig2.NeighborhoodSize) << fatal;
        expect(TimeSpan::FromSeconds(15.3) == federationConfig2.MessageTimeout) << fatal;
    }

    void Cases::ResetConfig()
    {
        FederationConfig::Test_Reset();
    }

    static const boost::ut::suite<"FederationConfigTestsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "FederationConfigTestsSuite/SmokeFederationConfig"_test = [] { Cases().SmokeFederationConfig(); };
        "FederationConfigTestsSuite/ResetConfig"_test = [] { Cases().ResetConfig(); };
    };
    }
}
