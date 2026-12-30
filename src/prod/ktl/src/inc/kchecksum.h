/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    kchecksum.h

Abstract:

    This file defines basic checksumming routines.

Author:

    Norbert P. Kusters (norbertk) 21-Nov-2010

Environment:

    Kernel mode and User mode

Notes:

--*/

class KChecksum {

    public:

        static const std::uint64_t LargePrime1 = 4002904963;
        static const std::uint64_t LargePrime2 = 4002900007;
        static std::int32_t DisableHwCrcAssist;

        static
        std::uint32_t
        Crc32(
            /* [in][byte_count(Size)] */ const void* Source,
            /* [in] */ std::uint32_t Size,
            /* [in] */ std::uint32_t InitialCrc = 0
            );

        static
        std::uint64_t
        Crc64(
            /* [in][byte_count(Size)] */ const void* Source,
            /* [in] */ std::uint32_t Size,
            /* [in] */ std::uint64_t InitialCrc = 0
            );

        static
        std::uint64_t
        Hash64(
            /* [in][byte_count(Size)] */ const void* Source,
            /* [in] */ std::uint32_t Size,
            /* [in] */ std::uint64_t InitialHash = LargePrime1*LargePrime2
            );

};
