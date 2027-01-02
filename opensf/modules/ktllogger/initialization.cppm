// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

export module opensf.ktllogger.initialization;

import std;
export import opensf.ktl.logger;

export namespace KtlLogger
{
    class KtlLoggerInitializationContext final : public KAsyncContextBase
    {
    public:
        using SPtr = KSharedPtr<KtlLoggerInitializationContext>;
        using CSPtr = KSharedPtr<KtlLoggerInitializationContext const>;
        static constexpr std::uint32_t WorkDirectoryCapacity = 1024;

        // Keep the stage numbers used in SF node traces.
        enum class Stage : std::uint32_t
        {
            Directory = 0, Open = 1, Memory = 2, AcceleratedFlush = 6, SharedLog = 8, Close = 9
        };
        using ErrorCallback = KDelegate<void(std::uint32_t, Stage, ktl::StatusCode)>;

        static ktl::StatusCode Create(KAllocator& allocator, std::uint32_t tag,
            ErrorCallback traceError, SPtr& context);

        void StartInitializeKtlLogger(
            KtlLogManager::MemoryThrottleLimits const& memory,
            KtlLogManager::AcceleratedFlushLimits const& flush,
            KtlLogManager::SharedLogContainerSettings const& sharedLog,
            wchar_t const* workDirectory, KAsyncContextBase* parent, CompletionCallback callback);

    private:
        friend void ::_delete<KtlLoggerInitializationContext>(KtlLoggerInitializationContext*);
        explicit KtlLoggerInitializationContext(ErrorCallback traceError);
        ~KtlLoggerInitializationContext() override = default;

        void OnStart() override;
        void OnCancel() override;
        void OnCompleted() override;
        void OnManagerCompletion(KAsyncContextBase*, KAsyncServiceBase&, ktl::StatusCode status);
        void OnConfigured(KAsyncContextBase*, KAsyncContextBase& operation);
        template<class Settings>
        void Configure(Stage stage, KtlLogManager::ConfigureCode code, Settings const& settings);
        void Close(ktl::StatusCode status);
        void TraceFailure(ktl::StatusCode status, std::source_location location = std::source_location::current());

        ErrorCallback traceError_;
        Stage stage_ = Stage::Directory;
        ktl::StatusCode finalStatus_ = ktl::status::success;
        KtlLogManager::MemoryThrottleLimits memory_{};
        KtlLogManager::AcceleratedFlushLimits flush_{};
        KtlLogManager::SharedLogContainerSettings sharedLog_{};
        KtlLogManager::SPtr manager_;
        KtlLogManager::AsyncConfigureContext::SPtr configure_;
        KBuffer::SPtr output_;
        std::uint32_t result_ = 0;
    };
}
