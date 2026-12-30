// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>
#include <shared_mutex>
namespace Data
{
    namespace Utilities
    {
        //
        // Wrapper over a SPtr that provides thread safe access to the pointer + debug info that is protected inside the SPtr
        //
        // When is this needed?
        //      1. A class has a SPtr member variable AND
        //      2. The SPtr is NOT a const AND
        //      3. The SPtr is re-assigned more than once after being constructed AND
        //      4. There can be racing reader threads that try to get a copy of the SPtr
        //
        // Usage:
        //      Put(__in_opt T *) -> Re-assigns the SPtr. nullptr is valid to reset the underlying SPtr
        //      T::SPtr Get() -> Provides a copy of the current SPtr
        //
        template<typename T>
        class ThreadSafeSPtrCache
            : KObject<ThreadSafeSPtrCache<T>>
        {
            K_DENY_COPY(ThreadSafeSPtrCache)

        public:
            
            //
            // Initialized with an optional value for the current pointer
            //
            ThreadSafeSPtrCache(/* [in][optional] */ T * const current)
                : KObject<ThreadSafeSPtrCache<T>>()
                , current_(current)
                , lock_()
            {
            }

            ThreadSafeSPtrCache()
                : KObject<ThreadSafeSPtrCache<T>>()
                , current_(nullptr)
                , lock_()
            {
            }

            ~ThreadSafeSPtrCache()
            {
                current_ = nullptr;
            }
            
            //
            // Thread safe method to re-assign the shared pointer
            //
            void Put(/* [in][optional] */ T * const newCurrent)
            {
                std::lock_guard guard(lock_);
                current_ = newCurrent;
            }

            //
            // Moves the SPtr into the the current value
            //
            void Put(/* [in] */ KSharedPtr<T> && newCurrent)
            {
                std::lock_guard guard(lock_);
                current_ = std::move(newCurrent);
            }

            //
            // Moves the SPtr into the the current value if matches
            //
            bool PutIf(/* [in] */ KSharedPtr<T> && newCurrent, /* [in] */ KSharedPtr<T> &current)
            {
                bool changed = false;

                std::lock_guard guard(lock_);

                if (current_ == current)
                {
                    current_ = std::move(newCurrent);
                    changed = true;
                }

                return changed;
            }

            //
            // Moves the SPtr into the the current value if matches
            //
            bool PutIf(/* [in] */ KSharedPtr<T> && newCurrent, /* [in] */ T *current)
            {
                bool changed = false;

                std::lock_guard guard(lock_);

                if (current_ == current)
                {
                    current_ = std::move(newCurrent);
                    changed = true;
                }

                return changed;
            }

            //
            // Thread safe method to read the shared pointer
            //
            KSharedPtr<T> Get() const
            {
                KSharedPtr<T> result = nullptr;

                {
                    std::shared_lock guard(lock_);
                    result = current_;
                }

                return result;
            }

        private:
            KSharedPtr<T> current_;
            mutable std::shared_mutex lock_;
        };

        //
        // Same as above, except this is for protecting access to CSPtr rather than just a SPtr
        //
        template<typename T>
        class ThreadSafeCSPtrCache
            : KObject<ThreadSafeCSPtrCache<T>>
        {
            K_DENY_COPY(ThreadSafeCSPtrCache)

        public:
            
            ThreadSafeCSPtrCache(/* [in][optional] */ T const * const current)
                : KObject<ThreadSafeCSPtrCache<T>>()
                , current_(current)
                , lock_()
            {
            }

            ~ThreadSafeCSPtrCache()
            {
                current_ = nullptr;
            }
            
            void Put(/* [in][optional] */ T const * const newCurrent)
            {
                std::lock_guard guard(lock_);
                current_ = newCurrent;
            }

            void Put(/* [in] */ KSharedPtr<const T> && newCurrent)
            {
                std::lock_guard guard(lock_);
                current_ = std::move(newCurrent);
            }

            KSharedPtr<const T> Get() const
            {
                KSharedPtr<const T> result = nullptr;
                
                {
                    std::shared_lock guard(lock_);
                    result = current_;
                }

                return result;
            }

        private:
            KSharedPtr<const T> current_;
            mutable std::shared_mutex lock_;
        };
    }
}
