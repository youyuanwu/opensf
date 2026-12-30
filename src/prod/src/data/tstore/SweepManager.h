//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

#pragma once
#include <mutex>

#define SWEEP_MANAGER_TAG 'swMG'

namespace Data
{
   namespace TStore
   {
      template <typename TKey, typename TValue>
      class SweepManager
         : public KObject<SweepManager<TKey, TValue>>
         , public KShared<SweepManager<TKey, TValue>>
      {
         K_FORCE_SHARED(SweepManager)

      public:
         static ktl::StatusCode Create(
            /* [in] */ ISweepProvider & sweepProvider,
            /* [in] */ ConsolidationManager<TKey, TValue>& consolidationManager,
            /* [in] */ StoreTraceComponent & traceComponent,
            /* [in] */ KAllocator & allocator,
            /* [out] */ SPtr & result)
         {
            ktl::StatusCode status;
            SPtr output = _new(CONSOLIDATIONMANAGER_TAG, allocator) SweepManager(sweepProvider, consolidationManager, traceComponent);

            if (!output)
            {
               status = STATUS_INSUFFICIENT_RESOURCES;
               return status;
            }

            status = output->Status();
            if (!ktl::status::succeeded(status))
            {
               return status;
            }

            result = std::move(output);
            return STATUS_SUCCESS;
         }

         __declspec(property(get = get_NumberOfSweepCycles, put = set_NumberOfSweepCycles)) std::uint32_t NumberOfSweepCycles;
         std::uint32_t get_NumberOfSweepCycles() const
         {
            return currentSweepCycle_;
         }

         __declspec(property(get = get_MemoryBufferSize, put = set_MemoryBufferSize)) std::int64_t MemoryBufferSize;
         std::int64_t get_MemoryBufferSize() const
         {
            return memoryBufferSize_;
         }

         void set_MemoryBufferSize(/* [in] */ std::int64_t value)
         {
            memoryBufferSize_ = value;
         }

         // Exposed for testability
         __declspec(property(get = get_TimeoutInMS, put = set_TimeoutInMS)) std::uint32_t TimeoutInMS;
         std::uint32_t get_TimeoutInMS()
         {
             return timeoutInMS_;
         }

         void set_TimeoutInMS(/* [in] */ std::uint32_t timeout)
         {
             timeoutInMS_ = timeout;
         }

         // Exposed for testability
         __declspec(property(get = get_SweepCompletionSource)) ktl::AwaitableCompletionSource<bool>::SPtr SweepCompletionSource;
         ktl::AwaitableCompletionSource<bool>::SPtr get_SweepCompletionSource()
         {
             return sweepCompletionSourceSPtr_;
         }
         
         ktl::Awaitable<void> SweepAsync()
         {
            ktl::AwaitableCompletionSource<bool>::SPtr sweepCompletionSourceSPtr = nullptr;

            ktl::StatusCode status = ktl::AwaitableCompletionSource<bool>::Create(this->GetThisAllocator(), this->GetThisAllocationTag(), sweepCompletionSourceSPtr);
            Diagnostics::Validate(status);

            K_LOCK_BLOCK(closeLock_)
            {
               if (isClosed_)
               {
                  co_return;
               }

               sweepCompletionSourceSPtr_ = sweepCompletionSourceSPtr;
            }

            ktl::CancellationToken cancellationToken = sweepTaskCancellationSourceSPtr_->Token;

            KFinally([&] { sweepCompletionSourceSPtr_->SetResult(true); });

            while (true)
            {
               if (cancellationToken.IsCancellationRequested)
               {
                  break;
               }

               // 1. Create a timer
               KTimer::SPtr localTimerSPtr = nullptr;
               status = KTimer::Create(localTimerSPtr, this->GetThisAllocator(), 'LYSA');
               Diagnostics::Validate(status);

               // Workaround for KTL issue
               timerSPtr_ = localTimerSPtr;

               // 2. Start the timer.
               co_await localTimerSPtr->StartTimerAsync(timeoutInMS_, nullptr);

               // 3. Sweep
               Sweep();
            }
         }

         ktl::Awaitable<void> CancelSweepTaskAsync()
         {
            // If sweep task is in progress, then cancel it
            K_LOCK_BLOCK(closeLock_)
            {
               isClosed_ = true;
               if (sweepTaskCancellationSourceSPtr_ != nullptr)
               {
                  sweepTaskCancellationSourceSPtr_->Cancel();
               }
            }

            if (timerSPtr_ != nullptr)
            {
               timerSPtr_->Cancel();
            }

            if (sweepCompletionSourceSPtr_ != nullptr)
            {
               co_await sweepCompletionSourceSPtr_->GetAwaitable();
            }
         }

         void Sweep()
         {
            std::int64_t storeSize = sweepProviderSPtr_->GetMemorySize();
            std::int64_t consolidatedStateSize = consolidationManagerSPtr_->GetMemorySize(sweepProviderSPtr_->GetEstimatedKeySize());

            ktl::CancellationToken cancellationToken = sweepTaskCancellationSourceSPtr_->Token;

            // case 1: Current size is lesser than 50% the size of threshold.
            if (storeSize < (memoryBufferSize_ * 0.5))
            {
               // If consolidated state size has increased, then do sweep else skip
               if (consolidatedStateSize > previousConsolidatedStateSize_)
               {
                  SweepUntilMemoryIsBelowThreshold(1, cancellationToken);
               }

               // Don't sweep otherwise
            } // case2: Current size is between 50 to 75% of the the threshold.
            else if (storeSize  < (memoryBufferSize_ * 0.75))
            {
               // If consolidated state size has increased, then do sweep else skip
               if (consolidatedStateSize > previousConsolidatedStateSize_)
               {
                  SweepUntilMemoryIsBelowThreshold(2, cancellationToken);
               }
               else
               {
                  SweepUntilMemoryIsBelowThreshold(1, cancellationToken);
               }
            } // Current size is between than 75% and threshold.
            else if(storeSize  < memoryBufferSize_)
            {
               SweepUntilMemoryIsBelowThreshold(2, cancellationToken);

            } // Current size is greater than memory threhsold, sweep aggresively.
            else
            {
               // Go upto a maximum of 6 cycles and then give up.
               SweepUntilMemoryIsBelowThreshold(6, cancellationToken, memoryBufferSize_);
            }

            previousConsolidatedStateSize_ = consolidatedStateSize;
         }

         void SweepUntilMemoryIsBelowThreshold(
            /* [in] */ std::uint32_t maxSweepCycles,
            /* [in] */ ktl::CancellationToken const & cancellationToken,
            /* [in][optional] */ std::int64_t memorySize = 0)
         {
            currentSweepCycle_ = 0;

            while (true)
            {
               if (cancellationToken.IsCancellationRequested)
               {
                  break;
               }
               currentSweepCycle_++;

               // Check store size
               std::int64_t startSize = sweepProviderSPtr_->GetMemorySize();
               ASSERT_IFNOT(startSize >= 0, "Start size {0} should not be negative", startSize);

               std::uint32_t currentSweepCount = consolidationManagerSPtr_->SweepConsolidatedState(cancellationToken);
               
               // Check size
               std::int64_t endSize = sweepProviderSPtr_->GetMemorySize();
               ASSERT_IFNOT(endSize >= 0, "End size {0} should not be negative", endSize);


               // Make sure we dont sweep when items have already been swept. If items get loaded soon after the sweepCount check, they will get evicted in the next sweep cycle.
               if (endSize < memorySize || currentSweepCycle_ == maxSweepCycles || currentSweepCycle_ > 2 && currentSweepCount == 0)
               {
                  break;
               }
            }
         }

         private:

            SweepManager(
               /* [in] */ ISweepProvider & sweepProvider,
               /* [in] */ ConsolidationManager<TKey, TValue> & consolidationManager,
               /* [in] */ StoreTraceComponent & traceComponent);

            std::uint32_t timeoutInMS_ = 5 * 60 * 1000;

            std::int64_t memoryBufferSize_ = 600 * 1024 * 1024;
            KSharedPtr<ISweepProvider> sweepProviderSPtr_;
            KSharedPtr<ConsolidationManager<TKey, TValue>> consolidationManagerSPtr_;

            StoreTraceComponent::SPtr traceComponent_;
            std::uint32_t currentSweepCycle_ = 0;
            ktl::CancellationTokenSource::SPtr sweepTaskCancellationSourceSPtr_ = nullptr;

            ktl::AwaitableCompletionSource<bool>::SPtr sweepCompletionSourceSPtr_ =  nullptr ;
            std::int64_t previousConsolidatedStateSize_ = 0;
            KTimer::SPtr timerSPtr_ = nullptr;
            std::mutex closeLock_;
            bool isClosed_ = false;
         };

         template <typename TKey, typename TValue>
         SweepManager<TKey, TValue>::SweepManager(
            /* [in] */ ISweepProvider & sweepProvider,
            /* [in] */ ConsolidationManager<TKey, TValue> & consolidationManager,
            /* [in] */ StoreTraceComponent & traceComponent) :
            sweepProviderSPtr_(&sweepProvider),
            consolidationManagerSPtr_(&consolidationManager),
            traceComponent_(&traceComponent)
         {
            ktl::StatusCode status = ktl::CancellationTokenSource::Create(this->GetThisAllocator(), this->GetThisAllocationTag(), sweepTaskCancellationSourceSPtr_);
            if (!ktl::status::succeeded(status))
            {
               this->SetConstructorStatus(status);
               return;
            }
         }

         template <typename TKey, typename TValue>
         SweepManager<TKey, TValue>::~SweepManager()
         {
         }
      }
   }
