// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/federation/NodeId.h"
#include "Common/LargeInteger.Test.Constants.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace FederationUnitTests
{
    using namespace Common;
    using namespace Federation;

    //   UnitTests for the NodeId class. The operators, walks and distances (except min) 
    //   are not tested as they are simple wrappers around LargeInteger operators which have been tested ow.
    //   
    class NodeIdTests
    {
    };

    namespace NodeIdTestsSuite
    {
    struct Cases : NodeIdTests
    {
        void MinDistanceIsCorrect();
        void PrecedesIsCorrect();
    };

    void Cases::MinDistanceIsCorrect()
    {
        LargeIntegerTestConstants consts;
        NodeId id1(consts.MaxMax);
        NodeId id2(consts.MaxZero);
        NodeId id3(consts.ZeroMax);
        NodeId id4(consts.ZeroZero);
        NodeId id5(consts.Test1);
        NodeId id6(consts.Test2);
        NodeId id7(consts.Test3);

        expect(id1.MinDist(id2) == consts.ZeroMax) << fatal;
        expect(id1.MinDist(id3) == consts.ZeroMax + LargeInteger::One) << fatal;
        expect(id1.MinDist(id4) == consts.ZeroOne) << fatal;
        expect(id1.MinDist(id5) == consts.Test1 - consts.MaxMax) << fatal;
        expect(id1.MinDist(id6) == consts.Test2MaxMaxMinDist) << fatal;
        expect(id1.MinDist(id7) == consts.Test3MaxMaxMinDist) << fatal;

        expect(id2.MinDist(id3) == consts.ZeroMax - consts.MaxZero) << fatal;
        expect(id2.MinDist(id4) == consts.ZeroMax + LargeInteger::One) << fatal;
        expect(id2.MinDist(id5) == consts.Test1 - consts.MaxZero) << fatal;
        expect(id2.MinDist(id6) == consts.Test2MaxZeroMinDist) << fatal;
        expect(id2.MinDist(id7) == consts.Test3MaxZeroMinDist) << fatal;

        expect(id3.MinDist(id4) == consts.ZeroMax) << fatal;
        expect(id3.MinDist(id5) == consts.ZeroMax - consts.Test1) << fatal;
        expect(id3.MinDist(id6) == consts.Test2ZeroMaxMinDist) << fatal;
        expect(id3.MinDist(id7) == consts.Test3ZeroMaxMinDist) << fatal;

        expect(id4.MinDist(id5) == consts.Test1 - consts.ZeroZero) << fatal;
        expect(id4.MinDist(id6) == consts.Test2ZeroZeroMinDist) << fatal;
        expect(id4.MinDist(id7) == consts.Test3ZeroZeroMinDist) << fatal;

        expect(id5.MinDist(id6) == consts.Test1Test2MinDist) << fatal;
        expect(id5.MinDist(id7) == consts.Test1Test3MinDist) << fatal;
        expect(id6.MinDist(id7) == consts.Test2Test3MinDist) << fatal;
    }

    // Tests the correctness of the Precedes function.
    void Cases::PrecedesIsCorrect()
    {
        LargeIntegerTestConstants consts;
        NodeId id1(consts.MaxMax);
        NodeId id2(consts.MaxZero);
        NodeId id3(consts.ZeroMax);
        NodeId id4(consts.ZeroZero);

        expect(!id1.Precedes(id2)) << fatal;
        expect(id1.Precedes(id3)) << fatal;
        expect(id1.Precedes(id4)) << fatal;
        expect(id2.Precedes(id3)) << fatal;
        expect(id2.Precedes(id4)) << fatal;
        expect(!id3.Precedes(id4)) << fatal;
    }

    static const boost::ut::suite<"NodeIdTestsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "NodeIdTestsSuite/MinDistanceIsCorrect"_test = [] { Cases().MinDistanceIsCorrect(); };
        "NodeIdTestsSuite/PrecedesIsCorrect"_test = [] { Cases().PrecedesIsCorrect(); };
    };
    }
}
