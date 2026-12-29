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
    KGuid(std::uint8_t Zero = true)
    {
        if (Zero)
        {
            SetToNull();
        }
    }

    KGuid(
        std::uint32_t const    Data1,
        std::uint16_t const   Data2,
        std::uint16_t const   Data3,
        std::uint8_t const    Data4,
        std::uint8_t const    Data5,
        std::uint8_t const    Data6,
        std::uint8_t const    Data7,
        std::uint8_t const    Data8,
        std::uint8_t const    Data9,
        std::uint8_t const    Data10,
        std::uint8_t const    Data11)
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

    KGuid(const GUID& Right)
    {
        KMemCpySafe(this, sizeof(KGuid), &Right, sizeof(GUID));
    }

    KGuid(const KGuid& Right)
    {
        KMemCpySafe(this, sizeof(KGuid), &Right, sizeof(GUID));
    }

    KGuid& operator=(const GUID& Right)
    {
        if (this != &Right)
        {
            KMemCpySafe(this, sizeof(KGuid), &Right, sizeof(GUID));
        }
        return *this;
    }

    KGuid& operator=(const KGuid& Right)
    {
        if (this != &Right)
        {
            KMemCpySafe(this, sizeof(KGuid), &Right, sizeof(GUID));
        }
        return *this;
    }

    std::uint8_t operator==(const GUID& Right) const
    {
        return std::memcmp(this, &Right, sizeof(GUID)) == 0;
    }

    std::uint8_t operator==(const KGuid& Right) const
    {
        return *this == static_cast<GUID const&>(Right);
    }

    std::uint8_t operator!=(const GUID& Right) const
    {
        return !(*this == Right);
    }

    std::uint8_t operator!=(const KGuid& Right) const
    {
        return !(*this == Right);
    }

    std::uint8_t IsNull() const
    {
        return *this == GUID{};
    }

    void SetToNull()
    {
        static_cast<GUID&>(*this) = {};
    }

    void Set(const GUID& Right)
    {
        if (this != &Right)
        {
            KMemCpySafe(this, sizeof(KGuid), &Right, sizeof(GUID));
        }
    }

    void CreateNew();
};

typedef KGuid* PKGuid;

static_assert(sizeof(GUID) == sizeof(KGuid), "KGuid and GUID sizes mismatch");
