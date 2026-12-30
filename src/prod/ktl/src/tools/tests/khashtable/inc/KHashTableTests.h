/*++

Copyright (c) Microsoft Corporation

Module Name:

    KHashTableTests.h

Abstract:

    Contains unit test case routine declarations.

    To add a new unit test case:
    1. Declare your test case routine in KHashTableTests.h.
    2. Add an entry to the gs_KuTestCases table in KHashTableTestCases.cpp.
    3. Implement your test case routine. The implementation can be in
    this file or any other file.

    --*/

#pragma once
#include <ktl.h>
#include <KmUser.h>

NTSTATUS
KHashTableTest(
    /* [in] */ int argc, /* [in][size_is(argc)] */ WCHAR* args[]
    );
