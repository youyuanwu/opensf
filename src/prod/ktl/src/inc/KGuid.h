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
    KGuid(/* [in] */ bool Zero = true)
    {
        if (Zero)
        {
            SetToNull();
        }
    }

    KGuid(
        /* [in] */ std::uint32_t const    Data1,
        /* [in] */ std::uint16_t const   Data2,
        /* [in] */ std::uint16_t const   Data3,
        /* [in] */ std::uint8_t const    Data4,
        /* [in] */ std::uint8_t const    Data5,
        /* [in] */ std::uint8_t const    Data6,
        /* [in] */ std::uint8_t const    Data7,
        /* [in] */ std::uint8_t const    Data8,
        /* [in] */ std::uint8_t const    Data9,
        /* [in] */ std::uint8_t const    Data10,
        /* [in] */ std::uint8_t const    Data11)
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

    KGuid(/* [in] */ const opensf::guid& Right) : opensf::guid(Right) {}

    KGuid(/* [in] */ const KGuid& Right) : opensf::guid(Right) {}

    KGuid& operator=(/* [in] */ const opensf::guid& Right)
    {
        Set(Right);
        return *this;
    }

    KGuid& operator=(/* [in] */ const KGuid& Right)
    {
        Set(Right);
        return *this;
    }

    bool operator==(/* [in] */ const opensf::guid& Right) const
    {
        return static_cast<opensf::guid const&>(*this) == Right;
    }

    bool operator==(/* [in] */ const KGuid& Right) const
    {
        return *this == static_cast<opensf::guid const&>(Right);
    }

    bool operator!=(/* [in] */ const opensf::guid& Right) const
    {
        return !(*this == Right);
    }

    bool operator!=(/* [in] */ const KGuid& Right) const
    {
        return !(*this == Right);
    }

    bool IsNull() const
    {
        return *this == opensf::guid{};
    }

    void SetToNull()
    {
        Set({});
    }

    void Set(/* [in] */ const opensf::guid& Right)
    {
        static_cast<opensf::guid&>(*this) = Right;
    }

    void CreateNew();
};

typedef KGuid* PKGuid;

static_assert(sizeof(opensf::guid) == sizeof(KGuid) && alignof(opensf::guid) == alignof(KGuid));
