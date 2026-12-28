// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstring>
#include <random>
#include "Common/BigInteger.h"
#include "Common/DateTime.h"
#include "Common/IntegerTypes.h"
#include "Common/LargeInteger.h"
#if defined(PLATFORM_UNIX)
#include <chrono>
#endif


using namespace std;
using namespace Common;

const Win32ULong MAX = 0xFFFFFFFF;
const Win32ULong SEED = static_cast<Win32ULong>(DateTime::Now().Ticks);
mt19937 engine(SEED);
uniform_int_distribution<Win32ULong> highestWordDistribution(1, MAX);
uniform_int_distribution<Win32ULong> wordDistribution(0, MAX);
uniform_int_distribution<Win32ULong> lengthDistribution(1, 100);

BigInteger::BigInteger(Win32ULong * digits, int size)
{
    digits_ = new Win32ULong[size];
    memcpy(digits_, digits, size * sizeof(Win32ULong));
    size_ = size;

    UpdateSize();
}

BigInteger::~BigInteger()
{
    delete[] digits_;
}

// Treats each BigInteger as a base 2^32 number
BigInteger & BigInteger::operator *=(BigInteger const & other)
{
    uint32 carry;
    uint64 temp;
    int i, j;

    Win32ULong * product = new Win32ULong[size_ + other.size_];

    memset(product, 0, size_ * sizeof(Win32ULong));

    for (j = 0; j < other.size_; ++j)
    {
        carry = 0;
        for (i = 0; i < size_; ++i)
        {
            temp = static_cast<uint64>(digits_[i]) * other.digits_[j] + product[i + j] + carry;
            product[i + j] = static_cast<Win32ULong>(temp);
            carry = temp >> 32;
        }

        product[j + size_] = carry;
    }

    delete[] digits_;

    digits_ = product;
    size_ += other.size_;

    UpdateSize();

    return *this;
}

BigInteger BigInteger::RandomBigInteger_()
{
    const int nDigits = lengthDistribution(engine);
    Win32ULong * digits = new Win32ULong[nDigits];

    int i;
    for (i = 0; i < nDigits - 1; ++i)
    {
        digits[i] = wordDistribution(engine);
    }

    digits[i] = highestWordDistribution(engine);

    BigInteger * randomInt = new BigInteger(digits, nDigits);

    delete[] digits;

    return *randomInt;
}

LargeInteger BigInteger::ToLargeInteger() const
{
    if (size_ == 0) return LargeInteger();

    uint64 high = 0, low = 0;

    switch (size_)
    {
    case 1:
        low = digits_[0];
        break;
    case 2:
        low = (static_cast<uint64>(digits_[1]) << 32) + digits_[0];
        break;
    case 3:
        high = digits_[2];
        low = (static_cast<uint64>(digits_[1]) << 32) + digits_[0];
        break;
    default:
        high = ((static_cast<uint64>(digits_[3])) << 32) + digits_[2];
        low = (static_cast<uint64>(digits_[1]) << 32) + digits_[0];
        break;
    }

    return LargeInteger(high, low);
}

void BigInteger::UpdateSize()
{
    while (size_ > 0 && digits_[size_ - 1] == 0)
    {
        --size_;
    }
}
