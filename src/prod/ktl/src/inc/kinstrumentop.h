/*++

    (c) 2016 by Microsoft Corp. All Rights Reserved.

    kinstrumentop.h

    Description:
      Kernel Template Library (KTL): Operation instrumentation framework

      Class that can be used by a component to track and report information
      that is used to provide instrumentation information about the
      operations that it performs. The class tracks things such as

          * Min, max and average time for an operation over a period
          * Min, max and average size for an operation over a period
          * Min, max and average time between operations over a period
      
      The component calls BeginOperation() right before the operation
      is started and then EndOperation() right when the operation is
      completed. KInstrumentedComponent will keep track of the
      operation times and sizes and provide an optional report to the
      KTL tracing stream.

      Very important note: KInstrumentedOperation is typically embeded
      in the users operation class while KInstrumentedComponent is
      typically created and held by the class for the component that performs
      the operation. The KInstrumented* classes do no synchronization or references
      counting but instead rely upon the classes that contain them to do
      that. As long as the containing classes do not have issues then
      these classes should not either; all methods are synchronous.

    History:
      alanwar          03-Nov-2017         Initial version.

--*/

#pragma once

#include <atomic>
#include <chrono>

class KInstrumentedComponent : public KShared<KInstrumentedComponent>, public KObject<KInstrumentedComponent>
{
    K_FORCE_SHARED(KInstrumentedComponent);
    using Clock = std::chrono::steady_clock;
    
    public:
        static ktl::StatusCode Create(/* [out] */ KInstrumentedComponent::SPtr& IC,
                               /* [in] */ KAllocator& Allocator,
                               /* [in] */ std::uint32_t AllocationTag
            );
        
        static const std::uint32_t DefaultReportFrequency = 60 * 1000;   // every minute
        
        ktl::StatusCode SetComponentName(
            /* [in] */ std::wstring_view Component
            );
        
        ktl::StatusCode SetComponentName(
            /* [in] */ std::wstring_view ComponentPrefix,
            /* [in] */ opensf::guid Guid
            );

        ktl::StatusCode SetComponentName(
            /* [in] */ std::wstring_view ComponentPrefix,
            /* [in] */ opensf::guid Guid1,
            /* [in] */ opensf::guid Guid2
            );

        inline void SetReportFrequency(
            /* [in] */ std::uint64_t ReportFrequency
        )
        {
            _ReportFrequency = ReportFrequency;
        }
        
        inline void Report()
        {
            KDbgPrintfInformational("%s: %d Operations, %lld Total Size, %lld Min Size, %lld Max Size, %lld Total ms, %lld Min ms, %lld Max ms, %lld Between Total ms, %lld Between Min ms, %lld Between Max ms",
                                    _ComponentName.c_str(),
                                    _OperationCount.load(),
                                    _OperationTotalSize.load(),
                                    _OperationMinSize,
                                    _OperationMaxSize,
                                    _OperationTotalTime.load(),
                                    _OperationMinTime,
                                    _OperationMaxTime,
                                    _BetweenOperationTotalTime.load(),
                                    _BetweenOperationMinTime,
                                    _BetweenOperationMaxTime                                                                        
                                   );
            _LastReportTime = Clock::now();
        }

        inline void StartSampling()
        {
            _SampleStartTime = Clock::now();
        }

        inline void Reset()
        {
            _OperationTotalTime = 0;
            _OperationMinTime = UINT64_MAX;
            _OperationMaxTime = 0;
            _OperationCount = 0;
            _OperationTotalSize = 0;
            _OperationMinSize = UINT64_MAX;
            _OperationMaxSize = 0;
            _LastOperationTime = Clock::time_point{};
            _BetweenOperationTotalTime = 0;
            _BetweenOperationMinTime = UINT64_MAX;
            _BetweenOperationMaxTime = 0;                                                       
        }
        
        inline void ResetSample()
        {
            //
            // Setting this to zero will indicate that sampling is
            // disabled. Do this so we can consistently zero the rest
            // of the counters
            //
            _SampleStartTime = Clock::time_point{};
            Reset();
            StartSampling();
        }

        inline void GetResults(
            /* [out] */ std::uint64_t& SampleTime,
            /* [out] */ std::uint32_t& OperationCount,
            /* [out] */ std::uint64_t& OperationMinSize,
            /* [out] */ std::uint64_t& OperationMaxSize,
            /* [out] */ std::int64_t& OperationTotalSize,
            /* [out] */ std::int64_t& OperationTotalTime,
            /* [out] */ std::uint64_t& OperationMinTime,
            /* [out] */ std::uint64_t& OperationMaxTime,
            /* [out] */ std::int64_t& BetweenOperationTotalTime,
            /* [out] */ std::uint64_t& BetweenOperationMinTime,
            /* [out] */ std::uint64_t& BetweenOperationMaxTime
        )
        {
            auto const start = _SampleStartTime.load();
            SampleTime = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count();
            OperationCount = _OperationCount;
            OperationMinSize = _OperationMinSize;
            OperationMaxSize = _OperationMaxSize;
            OperationTotalSize = _OperationTotalSize;
            OperationTotalTime = _OperationTotalTime;
            OperationMinTime = _OperationMinTime;
            OperationMaxTime = _OperationMaxTime;
            BetweenOperationTotalTime = _BetweenOperationTotalTime;
            BetweenOperationMinTime = _BetweenOperationMinTime;
            BetweenOperationMaxTime = _BetweenOperationMaxTime;
        }
    
        __inline void AccountForOperationStart()
        {
            auto const now = Clock::now();
            auto const last = _LastOperationTime.exchange(now);
            auto const between = last == Clock::time_point{} || now <= last ? 0 :
                std::chrono::duration_cast<std::chrono::milliseconds>(now - last).count();
            
            _BetweenOperationTotalTime += between;
            
            if (between < _BetweenOperationMinTime)
            {
                _BetweenOperationMinTime = between;
            }

            if (between > _BetweenOperationMaxTime)
            {
                _BetweenOperationMaxTime = between;
            }
        }
        
        inline void AccountForOperationEnd(
            /* [in] */ std::uint64_t OperationTime,
            /* [in] */ std::uint64_t OperationSize
        )
        {
            if (_SampleStartTime.load() == Clock::time_point{})
            {
                return;
            }

            ++_OperationCount;
            
            _OperationTotalTime += OperationTime;
            
            if (OperationTime < _OperationMinTime)
            {
                _OperationMinTime = OperationTime;
            }

            if (OperationTime > _OperationMaxTime)
            {
                _OperationMaxTime = OperationTime;
            }
            
            _OperationTotalSize += OperationSize;

            if (OperationSize < _OperationMinSize)
            {
                _OperationMinSize = OperationSize;
            }

            if (OperationSize > _OperationMaxSize)
            {
                _OperationMaxSize = OperationSize;
            }

            auto const elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - _LastReportTime);
            if (std::cmp_greater(elapsed.count(), _ReportFrequency))
            {
                Report();
                ResetSample();
            }
        }
        
    private:
        std::string _ComponentName;
        std::uint64_t _ReportFrequency;          // Use MAX_ULONGLONG to disable reporting
        
        Clock::time_point _LastReportTime{};

        std::atomic<Clock::time_point> _SampleStartTime{};
        std::atomic<std::int64_t> _OperationTotalTime{0};
        volatile std::uint64_t _OperationMinTime;
        volatile std::uint64_t _OperationMaxTime;

        std::atomic<std::int32_t> _OperationCount;
        std::atomic<std::int64_t> _OperationTotalSize{0};
        volatile std::uint64_t _OperationMinSize;
        volatile std::uint64_t _OperationMaxSize;

        std::atomic<Clock::time_point> _LastOperationTime{};
        std::atomic<std::int64_t> _BetweenOperationTotalTime{0};
        volatile std::uint64_t _BetweenOperationMinTime;
        volatile std::uint64_t _BetweenOperationMaxTime;
};

class KInstrumentedOperation
{
    public:
        KInstrumentedOperation();
        KInstrumentedOperation(/* [in] */ KInstrumentedComponent& InstrumentedComponent);
        ~KInstrumentedOperation();

        inline void SetInstrumentedComponent(
            /* [in] */ KInstrumentedComponent& InstrumentedComponent
        )
        {
            _InstrumentedComponent = &InstrumentedComponent;
        }
        
        inline void BeginOperation(
            )
        {
            _StartTime = std::chrono::steady_clock::now();
            _InstrumentedComponent->AccountForOperationStart();
        }

        inline void EndOperation(
            /* [in] */ std::uint64_t Size
            )
        {
            using namespace std::chrono;
            auto const elapsed = duration_cast<milliseconds>(steady_clock::now() - _StartTime);
            _InstrumentedComponent->AccountForOperationEnd(elapsed.count(), Size);
        }

    private:
        std::chrono::steady_clock::time_point _StartTime{};
        KInstrumentedComponent::SPtr _InstrumentedComponent;        
};
