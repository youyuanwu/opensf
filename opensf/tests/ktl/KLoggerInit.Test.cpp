import std;
import boost.ut;
import opensf.ktl.runtime;
import opensf.ktllogger.initialization;

namespace
{
    using namespace boost::ut;
    using Context = KtlLogger::KtlLoggerInitializationContext;
    using Stage = Context::Stage;
    using Memory = KtlLogManager::MemoryThrottleLimits;
    using Flush = KtlLogManager::AcceleratedFlushLimits;
    using SharedLog = KtlLogManager::SharedLogContainerSettings;

    struct Initialization
    {
        KAllocator& allocator = KtlSystem::GlobalNonPagedAllocator();
        Memory memory{};
        Flush flush{Flush::DefaultAccelerateFlushActiveTimerInMs, Flush::DefaultAccelerateFlushPassiveTimerInMs,
            Flush::DefaultAccelerateFlushActivePercent, Flush::DefaultAccelerateFlushPassivePercent};
        SharedLog sharedLog{};
        std::vector<std::pair<Stage, ktl::StatusCode>> failures;
        Context::SPtr context;

        Initialization()
        {
            memory.WriteBufferMemoryPoolMax = Memory::_DefaultWriteBufferMemoryPoolMax;
            memory.WriteBufferMemoryPoolMin = Memory::_DefaultWriteBufferMemoryPoolMin;
            memory.WriteBufferMemoryPoolPerStream = Memory::_DefaultWriteBufferMemoryPoolPerStream;
            memory.PinnedMemoryLimit = Memory::_DefaultPinnedMemoryLimit;
            memory.PeriodicFlushTimeInSec = Memory::_DefaultPeriodicFlushTimeInSec;
            memory.PeriodicTimerIntervalInSec = Memory::_DefaultPeriodicTimerIntervalInSec;
            memory.AllocationTimeoutInMs = Memory::_DefaultAllocationTimeoutInMs;
            memory.MaximumDestagingWriteOutstanding = Memory::_DefaultMaximumDestagingWriteOutstanding;
            memory.SharedLogThrottleLimit = 73;
            sharedLog.LogSize = SharedLog::_DefaultLogSize;
            sharedLog.MaximumNumberStreams = SharedLog::_DefaultMaximumNumberStreamsMin;
            auto trace = [this](std::uint32_t, Stage stage, ktl::StatusCode status) {
                failures.emplace_back(stage, status);
            };
            expect(Context::Create(allocator, KTL_TAG_TEST, Context::ErrorCallback(trace), context)
                == ktl::status::success) << fatal;
        }

        ktl::StatusCode Run(wchar_t const* directory = L"work")
        {
            failures.clear();
            KSynchronizer done;
            context->StartInitializeKtlLogger(memory, flush, sharedLog, directory, nullptr, done);
            auto status = done.WaitForCompletion();
            context->Reuse();
            return status;
        }

        void Reject(Stage stage, wchar_t const* directory = L"work",
            ktl::StatusCode traceStatus = ktl::status::invalid_parameter)
        {
            expect(Run(directory) == ktl::status::invalid_parameter);
            expect(failures.size() == 1 && failures.front() == std::pair{stage, traceStatus});
            expect(!allocator.GetKtlSystem().GetGlobalObjectSharedBase(L"OVERLAY_MANAGER"));
        }
    };

    const suite<"KtlLoggerInit"> tests = []
    {
        "KtlLoggerInit/DirectoryBounds"_test = [] {
            Initialization init;
            init.Reject(Stage::Directory, nullptr);
            std::array<wchar_t, Context::WorkDirectoryCapacity> path;
            path.fill(L'x');
            init.Reject(Stage::Directory, path.data(), ktl::status::buffer_too_small);
            path.back() = L'\0';
            expect(init.Run(path.data()) == ktl::status::success);
            expect(init.failures.empty());
        };

        "KtlLoggerInit/ConfigurationErrors"_test = [] {
            Initialization init;
            auto const memory = init.memory;
            init.memory.SharedLogThrottleLimit = 101;
            init.Reject(Stage::Memory);
            init.memory = memory;
            auto const flush = init.flush;
            init.flush.AccelerateFlushActivePercent = flush.AccelerateFlushPassivePercent - 1;
            init.Reject(Stage::AcceleratedFlush);
            init.flush = flush;
            init.sharedLog.LogSize = SharedLog::_DefaultLogSizeMin - 1;
            init.Reject(Stage::SharedLog);
            init.sharedLog.LogSize = SharedLog::_DefaultLogSizeMin;
            expect(init.Run() == ktl::status::success);
            expect(init.failures.empty());
            expect(!init.allocator.GetKtlSystem().GetGlobalObjectSharedBase(L"OVERLAY_MANAGER"));
        };

        "KtlLoggerInit/SharedManager"_test = [] {
            Initialization init;
            KtlLogManager::SPtr manager;
            auto status = KtlLogManager::CreateInproc(KTL_TAG_TEST, init.allocator, manager);
            expect(ktl::status::succeeded(status) && manager) << fatal;
            expect(ktl::SyncAwait(manager->OpenLogManagerAsync(nullptr)) == ktl::status::success) << fatal;
            expect(init.Run() == ktl::status::success);
            auto const configured = init.memory;
            init.memory.WriteBufferMemoryPoolMin = Memory::_DefaultWriteBufferMemoryPoolMinMin;
            init.memory.SharedLogThrottleLimit = 101;
            expect(init.Run() == ktl::status::invalid_parameter);

            KtlLogManager::AsyncConfigureContext::SPtr query;
            expect(manager->CreateAsyncConfigureContext(query) == ktl::status::success) << fatal;
            KSynchronizer done;
            KBuffer::SPtr output;
            std::uint32_t result = 0;
            query->StartConfigure(KtlLogManager::QueryMemoryThrottleUsage, nullptr, result, output, nullptr, done);
            expect(done.WaitForCompletion() == ktl::status::success) << fatal;
            using Usage = KtlLogManager::MemoryThrottleUsage;
            expect(output && output->QuerySize() == sizeof(Usage)) << fatal;
            auto const& usage = *static_cast<Usage const*>(output->GetBuffer());
            expect(usage.ConfiguredLimits.SharedLogThrottleLimit == configured.SharedLogThrottleLimit);
            expect(usage.TotalAllocationLimit == configured.WriteBufferMemoryPoolMin);
            expect(ktl::SyncAwait(manager->CloseLogManagerAsync(nullptr)) == ktl::status::success);
            expect(!init.allocator.GetKtlSystem().GetGlobalObjectSharedBase(L"OVERLAY_MANAGER"));
        };
    };
}
