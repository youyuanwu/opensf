/*++

Copyright (c) Microsoft Corporation

Module Name:

    KNetChannelTests.h

Abstract:

    Contains unit test case routine declarations.

    To add a new unit test case:
    1. Declare your test case routine in KNetChannelTests.h.
    2. Add an entry to the gs_KuTestCases table in KNetChannelTestCases.cpp.
    3. Implement your test case routine. The implementation can be in
    this file or any other file.

    --*/

#pragma once
#include <KmUser.h>

NTSTATUS
KNetChannelTest(
    int argc, WCHAR* args[]
    );
