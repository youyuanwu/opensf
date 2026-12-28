/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    knt.h

Abstract:

    KTL page size, clock and sleep helpers.

Author:

    Norbert P. Kusters (norbertk) 17-Nov-2010

Environment:

    User mode

Notes:

--*/

class KNt {

    public:

        static
        ULONG GetPageSize();

        static
        ULONGLONG
        GetTickCount64(
            );


        static
        LONGLONG
        GetSystemTime(
            );

        static
        LONGLONG
        GetPerformanceTime(
            );

        static
        VOID
        Sleep(
            __in ULONG Milliseconds
            );

};
