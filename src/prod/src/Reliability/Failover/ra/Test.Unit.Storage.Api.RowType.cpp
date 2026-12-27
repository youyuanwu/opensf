// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/EnumTrace.h"
#include "Storage.Api.RowType.h"

import boost.ut;
import opensf.common.formatting;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Reliability::ReconfigurationAgentComponent;
  
class TestRowType 
{
};

namespace Unit
{

namespace TestRowTypeSuite
{
struct Cases : TestRowType
{
    void RowTypeToString();
};

void Cases::RowTypeToString()
{
	// The tostring of a RowType is persisted in the lfum
    // Changing this will break backward compatibility
    expect(wformatString(Storage::Api::RowType::FailoverUnit) == L"FailoverUnitType") << fatal;
}

static const boost::ut::suite<"Unit/TestRowTypeSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestRowTypeSuite/RowTypeToString"_test = [] { Cases().RowTypeToString(); };
};
}

}
