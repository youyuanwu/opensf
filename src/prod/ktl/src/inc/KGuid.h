/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    KGuid.h

    Description:
      A comparable GUID struct.

      Generic definitions and all other includes

    History:
      RVD Group         26-Oct-2010         Initial version.

--*/

#pragma once

#include <cstring>

struct KGuid : public GUID
{
    KGuid(__in BOOLEAN Zero = TRUE)
    {
        if (Zero)
        {
            SetToNull();
        }
    }

    KGuid(
        __in ULONG const    Data1,
        __in USHORT const   Data2,
        __in USHORT const   Data3,
        __in UCHAR const    Data4,
        __in UCHAR const    Data5,
        __in UCHAR const    Data6,
        __in UCHAR const    Data7,
        __in UCHAR const    Data8,
        __in UCHAR const    Data9,
        __in UCHAR const    Data10,
        __in UCHAR const    Data11)
    {
        this->Data1 = Data1;
        this->Data2 = Data2;
        this->Data3 = Data3;
        this->Data4[0] = Data4;
        this->Data4[1] = Data5;
        this->Data4[2] = Data6;
        this->Data4[3] = Data7;
        this->Data4[4] = Data8;
        this->Data4[5] = Data9;
        this->Data4[6] = Data10;
        this->Data4[7] = Data11;
    }

    KGuid(__in const GUID& Right)
    {
        KMemCpySafe(this, sizeof(KGuid), &Right, sizeof(GUID));
    }

    KGuid(__in const KGuid& Right)
    {
        KMemCpySafe(this, sizeof(KGuid), &Right, sizeof(GUID));
    }

    KGuid& operator=(__in const GUID& Right)
    {
        if (this != &Right)
        {
            KMemCpySafe(this, sizeof(KGuid), &Right, sizeof(GUID));
        }
        return *this;
    }

    KGuid& operator=(__in const KGuid& Right)
    {
        if (this != &Right)
        {
            KMemCpySafe(this, sizeof(KGuid), &Right, sizeof(GUID));
        }
        return *this;
    }

    BOOLEAN operator==(__in const GUID& Right) const
    {
        return std::memcmp(this, &Right, sizeof(GUID)) == 0;
    }

    BOOLEAN operator==(__in const KGuid& Right) const
    {
        return *this == static_cast<GUID const&>(Right);
    }

    BOOLEAN operator!=(__in const GUID& Right) const
    {
        return !(*this == Right);
    }

    BOOLEAN operator!=(__in const KGuid& Right) const
    {
        return !(*this == Right);
    }

    BOOLEAN IsNull() const
    {
        return *this == GUID{};
    }

    VOID SetToNull()
    {
        static_cast<GUID&>(*this) = {};
    }

    VOID Set(__in const GUID& Right)
    {
        if (this != &Right)
        {
            KMemCpySafe(this, sizeof(KGuid), &Right, sizeof(GUID));
        }
    }

    VOID CreateNew()
    {
        HRESULT r = UuidCreate(this);
        KFatal(r == RPC_S_OK);
    }
};

typedef KGuid* PKGuid;

static_assert(sizeof(GUID) == sizeof(KGuid), "KGuid and GUID sizes mismatch");
