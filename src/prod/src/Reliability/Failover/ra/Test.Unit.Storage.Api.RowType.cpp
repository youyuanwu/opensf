// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <boost/test/unit_test.hpp>
#include "Common/EnumTrace.h"
#include "Storage.Api.RowType.h"

import std;
import opensf.common.formatting;

using namespace Common;
using namespace Reliability::ReconfigurationAgentComponent;
  
class TestRowType 
{
};

BOOST_AUTO_TEST_SUITE(Unit)

BOOST_FIXTURE_TEST_SUITE(TestRowTypeSuite, TestRowType)

BOOST_AUTO_TEST_CASE(RowTypeToString)
{
	// The tostring of a RowType is persisted in the lfum
    // Changing this will break backward compatibility
    BOOST_REQUIRE(wformatString(Storage::Api::RowType::FailoverUnit) == L"FailoverUnitType");
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE_END()
