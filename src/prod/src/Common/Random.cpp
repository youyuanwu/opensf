// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Random.h"
#include <cstdint>

#include <atomic>
#include <cstdlib>
#include <stddef.h>
#include <vector>
#include "Common/Stopwatch.h"
#include "Common/ThreadRandom.h"

namespace Common::ThreadRandom
{
    std::mt19937 & Engine()
    {
        thread_local std::mt19937 engine(std::random_device{}());
        return engine;
    }

    std::uint64_t NextBelow(std::uint64_t exclusiveMax)
    {
        return std::uniform_int_distribution<std::uint64_t>(0, exclusiveMax - 1)(Engine());
    }

    double NextDouble()
    {
        return std::uniform_real_distribution<double>()(Engine());
    }
}

namespace Common
{

    Random::Random()
    {
        static std::atomic<std::int32_t> seed{static_cast<std::int32_t>(Stopwatch::Now().Ticks / 10000)};
        Reseed(++seed);
    }

    Random::Random( int Seed )
    {
        Reseed( Seed );
    }

    void Random::Reseed( int Seed )
    {
        int ii;
        int mj, mk;

        initialSeed = Seed;

        // Initialize our Seed array.
        // This algorithm comes from Numerical Recipes in C (2nd Ed.)
        mj = MSEED - std::abs( Seed );
        SeedArray[ 55 ] = mj;
        mk = 1;

        // Apparently the range [1..55] is special (Knuth) and so we're wasting the 0'th position.
        for ( int i = 1; i < 55; i++ )
        {  
            ii = ( 21 * i ) % 55;
            SeedArray[ ii ] = mk;
            mk = mj - mk;
            if ( mk < 0 )
                mk += MBIG;
            mj = SeedArray[ ii ];
        }

        for ( int k = 1; k < 5; k++ )
        {
            for ( int i = 1; i < 56; i++ )
            {
                SeedArray[ i ] -= SeedArray[ 1 + ( i + 30 ) % 55 ];
                if ( SeedArray[ i ] < 0 )
                    SeedArray[ i ] += MBIG;
            }
        }

        inext = 0;
        inextp = 21;
    }

    int Random::Next()
    {
        return InternalSample();
    }

    int Random::Next( int minValue, int maxValue )
    {
        //argument_valid( minValue, ( minValue < = maxValue ) );

        std::int64_t range = ( std::int64_t ) maxValue - minValue;

        if ( range <= ( std::int64_t ) Int32_MaxValue )
            return( int )( Sample() * range ) + minValue;
        else
            return( int )(( std::int64_t )( GetSampleForLargeRange() * range ) + minValue );
    }

    int Random::Next( int maxValue )
    {
        //argument_valid( maxValue, maxValue >= 0 );

        return( int )( Sample() * maxValue );
    }

    unsigned char Random::NextByte()
    {
        return static_cast<unsigned char>(Sample() * 256);
    }

    double Random::NextDouble()
    { 
        return Sample();
    }

    void Random::NextBytes(std::vector<unsigned char> & buffer)
    {
        for ( size_t i = 0; i < buffer.size(); ++i )
        {
            buffer[i] = static_cast<unsigned char>(Next(Byte_MaxValue));
        }
    }

    double Random::Sample()
    {
        //Including this division at the end gives us significantly improved
        //random number distribution.
        return InternalSample() * ( 1.0 / MBIG );
    }

    int Random::InternalSample()
    {
        int retVal;
        int locINext = inext;
        int locINextp = inextp;

        if ( ++locINext >= 56 )
            locINext = 1;
        if ( ++locINextp >= 56 )
            locINextp = 1;

        retVal = SeedArray[ locINext ] - SeedArray[ locINextp ];

        if ( retVal < 0 )
            retVal += MBIG;

        SeedArray[ locINext ] = retVal;

        inext = locINext;
        inextp = locINextp;

        return retVal;
    }

    /// < remarks >
    /// The distribution of double value returned by Sample 
    /// is not distributed well enough for a large range.
    /// If we use Sample for a range [Int32.MinValue..Int32.MaxValue)
    /// We will end up getting even numbers only.
    /// < /remarks >
    double Random::GetSampleForLargeRange()
    {
        int result = InternalSample();

        // Note we can't use addition here. The distribution will be bad if we do that.
        bool negative = ( InternalSample() % 2 == 0 );  // decide the sign based on second sample

        if ( negative )
            result = -result;

        double d = result;
        d += ( Int32_MaxValue - 1 ); // get a number in range [0 .. 2 * Int32MaxValue - 1)
        d /= 2 * ( unsigned )Int32_MaxValue - 1  ;              
        return d;
    }
}
