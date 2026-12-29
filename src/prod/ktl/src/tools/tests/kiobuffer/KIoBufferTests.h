/*++

Copyright (c) Microsoft Corporation

Module Name:

    KIoBufferTests.h

Abstract:

    Contains unit test case routine declarations.

    To add a new unit test case:
    1. Declare your test case routine in KIoBufferTests.h.
    2. Add an entry to the gs_KuTestCases table in KIoBufferTestCases.cpp.
    3. Implement your test case routine. The implementation can be in
    this file or any other file.

    --*/

#pragma once
#include <KmUser.h>

NTSTATUS
KIoBufferTest(
    int argc, WCHAR* args[]
    );
