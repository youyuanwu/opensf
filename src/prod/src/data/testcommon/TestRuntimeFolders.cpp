// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "data/utilities/UtilityBase.h"
#include "data/txnreplicator/common/IRuntimeFolders.h"
#include "TestRuntimeFolders.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::TestCommon;

#define TESTRUNTIMEFOLDER 'FtRT'

TestRuntimeFolders::TestRuntimeFolders(/* [in] */ wchar_t const * workingDirectory)
    : KObject()
    , KShared()
    , workDirectory_()
{
    ktl::StatusCode status = KString::Create(workDirectory_, GetThisAllocator(), workingDirectory);
    THROW_ON_FAILURE(status);
}

TestRuntimeFolders::~TestRuntimeFolders()
{
}

TxnReplicator::IRuntimeFolders::SPtr TestRuntimeFolders::Create(
    /* [in] */ wchar_t const * workingDirectory,
    /* [in] */ KAllocator & allocator)
{
    TestRuntimeFolders * pointer = _new(TESTRUNTIMEFOLDER, allocator) TestRuntimeFolders(workingDirectory);
    THROW_ON_ALLOCATION_FAILURE(pointer);

    return TxnReplicator::IRuntimeFolders::SPtr(pointer);
}

wchar_t const * TestRuntimeFolders::get_WorkDirectory() const
{
    return *workDirectory_;
}
