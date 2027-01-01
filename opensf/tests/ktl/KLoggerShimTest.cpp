#include "KtlLogShimKernel.h"
#include "KtlTestDirectory.h"

import std;

static void CheckIdOrder()
{
    // Data2 outweighs Data1 in the first native word; the second word breaks ties.
    opensf::guid first{2, 0, 0, {0xff}};
    opensf::guid second{1, 1, 0, {0}};
    opensf::guid third{1, 1, 0, {1}};
    KInvariant(ktl::log::compare_ids(first, second) < 0);
    KInvariant(ktl::log::compare_ids(third, second) > 0);
    KInvariant(ktl::log::compare_ids(first, first) == 0);
}

static void ConfigureSharedLog(KtlLogManager& manager, KAllocator& allocator, std::wstring const& alternatePath)
{
    using Settings = KtlLogManager::SharedLogContainerSettings;
    KtlLogManager::AsyncConfigureContext::SPtr configure;
    KInvariant(manager.CreateAsyncConfigureContext(configure) == STATUS_SUCCESS);
    KBuffer::SPtr input, output;
    KInvariant(KBuffer::Create(sizeof(Settings), input, allocator) == STATUS_SUCCESS);
    auto settings = std::construct_at(static_cast<Settings*>(input->GetBuffer()));
    KInvariant(alternatePath.size() < std::size(settings->Path));
    std::copy_n(alternatePath.c_str(), alternatePath.size() + 1, settings->Path);
    KGuid id;
    id.CreateNew();
    settings->LogContainerId = id;
    settings->MaximumNumberStreams = Settings::_DefaultMaximumNumberStreamsMin;
    settings->Flags = KtlLogManager::FlagSparseFile;
    auto apply = [&] {
        KSynchronizer done;
        std::uint32_t result = 0;
        configure->StartConfigure(KtlLogManager::ConfigureSharedLogContainerSettings, input.RawPtr(),
                                  result, output, nullptr, done);
        return done.WaitForCompletion();
    };
    settings->LogSize = Settings::_DefaultLogSizeMin - 1;
    KInvariant(apply() == STATUS_INVALID_PARAMETER);
    configure->Reuse();
    settings->LogSize = Settings::_DefaultLogSizeMin;
    KInvariant(apply() == STATUS_SUCCESS);
    std::destroy_at(settings);
}

static void CheckContainerAndNotifications(KtlLogManager& manager, KAllocator& allocator)
{
    using ktl::SyncAwait;
    using Notification = KtlLogStream::AsyncStreamNotificationContext;
    KtlTestDirectory directory;
    auto path = [&](const char* name) {
        KString::SPtr result;
        auto value = directory.path(name);
        KInvariant(KString::Create(result, allocator, value.c_str()) == STATUS_SUCCESS);
        return KString::CSPtr(result.RawPtr());
    };

    constexpr auto size = 64 * 1024 * 1024;
    // Unify must honor the caller's path even for the default application shared log.
    ConfigureSharedLog(manager, allocator, directory.path("alternate"));
    KtlLogContainerId containerId(KGuid(0x3CA2CCDA, 0xDD0F, 0x49c8, 0xA7, 0x41, 0x62, 0xAA, 0xC0, 0xD4, 0xEB, 0x62));
    auto containerPath = path("container");
    KtlLogContainer::SPtr container;
    {
        KtlLogManager::AsyncCreateLogContainer::SPtr create;
        KInvariant(manager.CreateAsyncCreateLogContainerContext(create) == STATUS_SUCCESS);
        KInvariant(SyncAwait(create->CreateLogContainerAsync(*containerPath, containerId,
            size, 4, 1024 * 1024, KtlLogManager::FlagSparseFile, container, nullptr)) == STATUS_SUCCESS);
    }
    KInvariant(std::filesystem::exists(directory.file("container")));
    KInvariant(!std::filesystem::exists(directory.file("alternate")));
    KGuid id;
    id.CreateNew();
    KtlLogStream::SPtr stream;
    {
        KtlLogContainer::AsyncCreateLogStreamContext::SPtr create;
        KBuffer::SPtr security;
        KInvariant(container->CreateAsyncCreateLogStreamContext(create) == STATUS_SUCCESS);
        KInvariant(SyncAwait(create->CreateLogStreamAsync(KtlLogStreamId(id), KtlLogInformation::KtlLogDefaultStreamType(),
            nullptr, path("stream"), security, 65536, size, 1024 * 1024,
            KtlLogContainer::AsyncCreateLogStreamContext::FlagSparseFile, stream, nullptr)) == STATUS_SUCCESS);
    }

    auto startWait = [](Notification& wait, std::uint64_t threshold, KSynchronizer& done) {
        wait.StartWaitForNotification(Notification::LogSpaceUtilization, threshold, nullptr, done);
        // This callback runs in the wait's apartment after OnStart has registered it.
        KSynchronizer registered;
        KInvariant(wait.CallbackAsyncContext(KTL_TAG_TEST, registered) == STATUS_PENDING);
        KInvariant(registered.WaitForCompletion() == STATUS_SUCCESS);
    };

    Notification::SPtr wait, higher;
    KSynchronizer done, closed;
    KInvariant(stream->CreateAsyncStreamNotificationContext(wait) == STATUS_SUCCESS);
    KInvariant(stream->CreateAsyncStreamNotificationContext(higher) == STATUS_SUCCESS);
    startWait(*wait, 90, done);
    KInvariant(wait->Cancel());
    KInvariant(done.WaitForCompletion() == STATUS_CANCELLED);

    wait->Reuse();
    startWait(*higher, 95, closed);
    startWait(*wait, 90, done);
    static_cast<KtlLogStreamKernel&>(*stream).CheckThresholdContexts(90);
    KInvariant(done.WaitForCompletion() == STATUS_SUCCESS);
    KInvariant(higher->Status() == STATUS_PENDING);
    KInvariant(SyncAwait(stream->CloseAsync(nullptr)) == STATUS_SUCCESS);
    KInvariant(closed.WaitForCompletion() == STATUS_CANCELLED);
    higher.Reset();
    wait.Reset();
    stream.Reset();
    KInvariant(SyncAwait(container->CloseAsync(nullptr)) == STATUS_SUCCESS);
    container.Reset();
    {
        KtlLogManager::AsyncOpenLogContainer::SPtr open;
        KInvariant(manager.CreateAsyncOpenLogContainerContext(open) == STATUS_SUCCESS);
        KInvariant(SyncAwait(open->OpenLogContainerAsync(*containerPath, containerId, nullptr, container)) == STATUS_SUCCESS);
    }
    KInvariant(SyncAwait(container->CloseAsync(nullptr)) == STATUS_SUCCESS);
    container.Reset();
    KtlLogManager::AsyncDeleteLogContainer::SPtr remove;
    KInvariant(manager.CreateAsyncDeleteLogContainerContext(remove) == STATUS_SUCCESS);
    KInvariant(SyncAwait(remove->DeleteLogContainerAsync(*containerPath, containerId, nullptr)) == STATUS_SUCCESS);
    KInvariant(!std::filesystem::exists(directory.file("container")));
}

static void CheckManager(KAllocator& allocator)
{
    KtlLogManager::SPtr manager;
    auto status = KtlLogManager::CreateInproc(KTL_TAG_TEST, allocator, manager);
    KInvariant(ktl::status::succeeded(status) && manager);
    KInvariant(ktl::SyncAwait(manager->OpenLogManagerAsync(nullptr)) == ktl::status::success);
    {
        KtlLogManager::AsyncConfigureContext::SPtr query;
        KInvariant(manager->CreateAsyncConfigureContext(query) == ktl::status::success);
        KSynchronizer done;
        KBuffer::SPtr buffer;
        std::uint32_t result = 0;
        query->StartConfigure(KtlLogManager::QueryMemoryThrottleUsage, nullptr, result, buffer, nullptr, done);
        KInvariant(done.WaitForCompletion() == ktl::status::success);

        // Preserve the original query payload layout.
        using Usage = KtlLogManager::MemoryThrottleUsage;
        static_assert(sizeof(Usage) == 96 && offsetof(Usage, IsUnderMemoryPressure) == 88);
        KInvariant(buffer && buffer->QuerySize() == sizeof(Usage));
        auto const& usage = *static_cast<Usage const*>(buffer->GetBuffer());
        KInvariant(usage.CurrentAllocations == 0 && usage.IsUnderMemoryPressure == 0);
        KInvariant(usage.ConfiguredLimits.SharedLogThrottleLimit ==
                   KtlLogManager::MemoryThrottleLimits::_DefaultSharedLogThrottleLimit);
    }
    CheckContainerAndNotifications(*manager, allocator);
    KInvariant(ktl::SyncAwait(manager->CloseLogManagerAsync(nullptr)) == ktl::status::success);
    manager.Reset();
}

int main()
{
    CheckIdOrder();
    KInvariant(KtlSystem::Initialize() == ktl::status::success);
    CheckManager(KtlSystem::GlobalNonPagedAllocator());
    KtlSystem::Shutdown();
}
