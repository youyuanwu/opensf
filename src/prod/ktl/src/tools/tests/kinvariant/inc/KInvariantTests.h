/*++

Copyright (c) Microsoft Corporation

Module Name:

    KInvariantTests.h

Abstract:

    Contains unit test case routine declarations.

    To add a new unit test case:
    1. Declare your test case routine in KInvariantTests.h.
    2. Add an entry to the gs_KuTestCases table in KInvariantTestCases.cpp.
    3. Implement your test case routine. The implementation can be in
    this file or any other file.

    --*/

#pragma once
#include <ktl.h>
#include <KmUser.h>

NTSTATUS
KInvariantTest(
    __in int argc,
    __in_ecount(argc) WCHAR* args[]
    );

