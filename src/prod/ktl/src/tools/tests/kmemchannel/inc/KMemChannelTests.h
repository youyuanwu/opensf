/*++

Copyright (c) Microsoft Corporation

Module Name:

    KMemChannelTests.h

Abstract:

    Contains unit test case routine declarations.

    To add a new unit test case:
    1. Declare your test case routine in KMemChannelTests.h.
    2. Add an entry to the gs_KuTestCases table in KMemChannelTestCases.cpp.
    3. Implement your test case routine. The implementation can be in
    this file or any other file.

    --*/

#pragma once
#include <ktl.h>
#include <KmUser.h>

NTSTATUS
KMemChannelTest(
    int argc, WCHAR* args[]
    );
