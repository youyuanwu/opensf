// (c) 2010 by Microsoft Corp. All Rights Reserved.
#pragma once

#define K_UNIQUE_NAME_2(x,y) x##y
#define K_UNIQUE_NAME_1(x,y) K_UNIQUE_NAME_2(x,y)
#define K_MAKE_UNIQUE_NAME(x) K_UNIQUE_NAME_1(x,__COUNTER__)

// Preserve the single-iteration scope: break and continue both leave the lock block.
#define K_LOCK_BLOCK_IMPL(lock, guard) \
    for (std::unique_lock guard{lock}; guard.owns_lock(); guard.unlock())
#define K_LOCK_BLOCK(lock) K_LOCK_BLOCK_IMPL(lock, K_MAKE_UNIQUE_NAME(_localHiddenLock))

#if DBG
#define KAssert(expr) ((expr) ? true : (__builtin_debugtrap(), false))
#else
#define KAssert(expr) ((void)0)
#endif

// Preserve expression text and overloaded operator! for legacy conditions.
#define KFatal(_exp) ::ktl::Invariant(!!(_exp), #_exp)
#define KInvariant(_exp) KFatal(_exp)
