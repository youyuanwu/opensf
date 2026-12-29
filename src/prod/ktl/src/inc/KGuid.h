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

#include <cstdint>
#include <opensf/guid.h>

struct KGuid : public opensf::guid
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

    KGuid(const opensf::guid& Right) : opensf::guid(Right) {}

    KGuid(const KGuid& Right) : opensf::guid(Right) {}

    KGuid& operator=(const opensf::guid& Right)
    {
        Set(Right);
        return *this;
    }

    KGuid& operator=(const KGuid& Right)
    {
        Set(Right);
        return *this;
    }

    std::uint8_t operator==(const opensf::guid& Right) const
    {
        return static_cast<opensf::guid const&>(*this) == Right;
    }

    std::uint8_t operator==(const KGuid& Right) const
    {
        return *this == static_cast<opensf::guid const&>(Right);
    }

    std::uint8_t operator!=(const opensf::guid& Right) const
    {
        return !(*this == Right);
    }

    std::uint8_t operator!=(const KGuid& Right) const
    {
        return !(*this == Right);
    }

    std::uint8_t IsNull() const
    {
        return *this == opensf::guid{};
    }

    void SetToNull()
    {
        Set({});
    }

    void Set(const opensf::guid& Right)
    {
        static_cast<opensf::guid&>(*this) = Right;
    }

    void CreateNew();
};

typedef KGuid* PKGuid;

static_assert(sizeof(opensf::guid) == sizeof(KGuid) && alignof(opensf::guid) == alignof(KGuid));
