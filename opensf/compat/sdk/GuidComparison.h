#pragma once

#include <FabricAbi.h>
#include <string.h>

#ifdef __cplusplus
#define REFGUID const GUID &
extern "C++"
{
inline int IsEqualGUID(REFGUID left, REFGUID right)
{
    return !memcmp(&left, &right, sizeof(GUID));
}
inline int operator==(REFGUID left, REFGUID right)
{
    return IsEqualGUID(left, right);
}
inline int operator!=(REFGUID left, REFGUID right)
{
    return !IsEqualGUID(left, right);
}
}
#else
#define REFGUID const GUID *
#endif
