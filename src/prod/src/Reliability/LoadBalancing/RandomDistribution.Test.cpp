// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <map>
#include "Common/IntegerTypes.h"
#include "RandomDistribution.h"

import boost.ut;
import opensf.common.formatting;

using boost::ut::expect;
using boost::ut::fatal;

namespace PlacementAndLoadBalancingUnitTest
{
    using namespace std;
    using namespace Common;
    using namespace Reliability::LoadBalancingComponent;

    class TestRandomDistribution
    {
    protected:
        TestRandomDistribution()
        {
            expect(ClassSetup()) << fatal;
        }
        bool ClassSetup();
        uint32_t seed_;
    };

    namespace RandomDistributionTestSuite
    {
    struct Cases : TestRandomDistribution
    {
        void AllOnesDistributionTest();
        void UniformDistributionTest();
        void ExponentialDistributionTest();
        void GaussianDistributionTest();
        void RandomSeedTest();
    };

    void Cases::AllOnesDistributionTest()
    {
        RandomDistribution rd(seed_);
        DistributionMap distribution =
            rd.GenerateDistribution(10000, RandomDistribution::Enum::AllOnes);

        expect(1u == distribution.size()) << fatal;
        expect(10000u == rd.GetNumberOfSamples(distribution)) << fatal;

        expect(10000u == distribution[1]) << fatal;
    }

    void Cases::UniformDistributionTest()
    {
        RandomDistribution rd(seed_);
        DistributionMap distribution =
            rd.GenerateDistribution(10000, RandomDistribution::Enum::Uniform, -50, 49);

        expect(100u == distribution.size()) << fatal;
        expect(10000u == rd.GetNumberOfSamples(distribution)) << fatal;

        for (int i = -50; i <= 49; i++)
        {
            expect(100u == distribution[i]) << fatal;
        }
    }

    void Cases::ExponentialDistributionTest()
    {
        RandomDistribution rd(seed_);
        DistributionMap distribution =
            rd.GenerateDistribution(10000, RandomDistribution::Enum::Exponential, -50, 50);

        expect(10000u == rd.GetNumberOfSamples(distribution)) << fatal;
    }

    void Cases::GaussianDistributionTest()
    {
        RandomDistribution rd(seed_);
        DistributionMap distribution =
            rd.GenerateDistribution(10000, RandomDistribution::Enum::Gaussian, -50, 50);

        expect(10000u == rd.GetNumberOfSamples(distribution)) << fatal;
    }

    void Cases::RandomSeedTest()
    {
        RandomDistribution rd1(100);
        RandomDistribution rd2(200);
        RandomDistribution rd3(200);

        DistributionMap d1_g = rd1.GenerateDistribution(10000, RandomDistribution::Enum::Gaussian, -50, 49);
        DistributionMap d2_g = rd2.GenerateDistribution(10000, RandomDistribution::Enum::Gaussian, -50, 49);
        DistributionMap d3_g = rd3.GenerateDistribution(10000, RandomDistribution::Enum::Gaussian, -50, 49);

        expect(d2_g == d3_g) << fatal;
        expect(d1_g != d2_g) << fatal;
        expect(d1_g != d3_g) << fatal;

        DistributionMap d1_e = rd1.GenerateDistribution(10000, RandomDistribution::Enum::Exponential, -50, 49);
        DistributionMap d2_e = rd2.GenerateDistribution(10000, RandomDistribution::Enum::Exponential, -50, 49);
        DistributionMap d3_e = rd3.GenerateDistribution(10000, RandomDistribution::Enum::Exponential, -50, 49);

        expect(d2_e == d3_e) << fatal;
        expect(d1_e != d2_e) << fatal;
        expect(d1_e != d3_e) << fatal;
    }

    static const boost::ut::suite<"RandomDistributionTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "RandomDistributionTestSuite/AllOnesDistributionTest"_test = [] { Cases().AllOnesDistributionTest(); };
        "RandomDistributionTestSuite/UniformDistributionTest"_test = [] { Cases().UniformDistributionTest(); };
        "RandomDistributionTestSuite/ExponentialDistributionTest"_test = [] { Cases().ExponentialDistributionTest(); };
        "RandomDistributionTestSuite/GaussianDistributionTest"_test = [] { Cases().GaussianDistributionTest(); };
        "RandomDistributionTestSuite/RandomSeedTest"_test = [] { Cases().RandomSeedTest(); };
    };
    }

    bool TestRandomDistribution::ClassSetup()
    {
        seed_ = 500;
        return true;
    }
}
