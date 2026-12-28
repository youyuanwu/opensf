#pragma once

#include <winerror.h>

// KTL's allocation and length calculations require an HRESULT and a sentinel on overflow.
namespace opensf::compat
{
    template <class T>
    inline HRESULT checked_result(bool overflow, T *result)
    {
        if (!overflow) return S_OK;
        *result = static_cast<T>(-1);
        return HRESULT_FROM_WIN32(ERROR_ARITHMETIC_OVERFLOW);
    }
}

inline HRESULT ULongAdd(ULONG x, ULONG y, ULONG *result)
{
    return opensf::compat::checked_result(__builtin_add_overflow(x, y, result), result);
}
inline HRESULT UShortAdd(USHORT x, USHORT y, USHORT *result)
{
    return opensf::compat::checked_result(__builtin_add_overflow(x, y, result), result);
}
inline HRESULT SizeTAdd(size_t x, size_t y, size_t *result)
{
    return opensf::compat::checked_result(__builtin_add_overflow(x, y, result), result);
}
inline HRESULT ULongMult(ULONG x, ULONG y, ULONG *result)
{
    return opensf::compat::checked_result(__builtin_mul_overflow(x, y, result), result);
}
inline HRESULT ULongSub(ULONG x, ULONG y, ULONG *result)
{
    return opensf::compat::checked_result(__builtin_sub_overflow(x, y, result), result);
}
inline HRESULT ULongPtrSub(ULONG_PTR x, ULONG_PTR y, ULONG_PTR *result)
{
    return opensf::compat::checked_result(__builtin_sub_overflow(x, y, result), result);
}
inline HRESULT ULongLongToULong(ULONGLONG x, ULONG *result)
{
    *result = static_cast<ULONG>(x);
    return opensf::compat::checked_result(x > UINT32_MAX, result);
}
inline HRESULT SizeTToLong(size_t x, LONG *result)
{
    *result = static_cast<LONG>(x);
    return opensf::compat::checked_result(x > INT32_MAX, result);
}
#define SizeTToULong ULongLongToULong
