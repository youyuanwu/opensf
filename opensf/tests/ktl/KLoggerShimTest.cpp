#include "KtlLogShimKernel.h"
#include "KtlTestDirectory.h"

import std;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

static_assert(!std::same_as<OverlayManagerBase::AsyncCreateLog, RvdLogManager::AsyncCreateLog>);
static_assert(!std::same_as<OverlayLogBase::AsyncOpenLogStreamContext, RvdLog::AsyncOpenLogStreamContext>);
static_assert(!std::same_as<OverlayStreamBase::AsyncReadContext, RvdLogStream::AsyncReadContext>);

void CheckRecordQueries(KtlLogStream& stream, KAllocator& allocator);
void CheckLogicalRecord(KAllocator& allocator);
void CheckServiceQueue(KAllocator& allocator);
void CheckMetadataCopies(KAllocator& allocator, std::filesystem::path file, std::wstring_view path);

static void CheckIdOrder()
{
    // Data2 outweighs Data1 in the first native word; the second word breaks ties.
    opensf::guid first{2, 0, 0, {0xff}};
    opensf::guid second{1, 1, 0, {0}};
    opensf::guid third{1, 1, 0, {1}};
    expect(ktl::log::compare_ids(first, second) < 0);
    expect(ktl::log::compare_ids(third, second) > 0);
    expect(ktl::log::compare_ids(first, first) == 0);
}

static void ConfigureSharedLog(KtlLogManager& manager, KAllocator& allocator, std::wstring const& alternatePath)
{
    using Settings = KtlLogManager::SharedLogContainerSettings;
    KtlLogManager::AsyncConfigureContext::SPtr configure;
    expect(manager.CreateAsyncConfigureContext(configure) == STATUS_SUCCESS) << fatal;
    KBuffer::SPtr input, output;
    expect(KBuffer::Create(sizeof(Settings), input, allocator) == STATUS_SUCCESS) << fatal;
    auto settings = std::construct_at(static_cast<Settings*>(input->GetBuffer()));
    expect(alternatePath.size() < std::size(settings->Path)) << fatal;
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
    expect(apply() == STATUS_INVALID_PARAMETER) << fatal;
    configure->Reuse();
    settings->LogSize = Settings::_DefaultLogSizeMin;
    expect(apply() == STATUS_SUCCESS) << fatal;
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
        expect(KString::Create(result, allocator, value.c_str()) == STATUS_SUCCESS) << fatal;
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
        expect(manager.CreateAsyncCreateLogContainerContext(create) == STATUS_SUCCESS) << fatal;
        expect(SyncAwait(create->CreateLogContainerAsync(*containerPath, containerId,
            size, 4, 1024 * 1024, KtlLogManager::FlagSparseFile, container, nullptr)) == STATUS_SUCCESS) << fatal;
    }
    expect(std::filesystem::exists(directory.file("container")));
    expect(!std::filesystem::exists(directory.file("alternate")));
    KGuid id;
    id.CreateNew();
    KtlLogStream::SPtr stream;
    {
        KtlLogContainer::AsyncCreateLogStreamContext::SPtr create;
        KBuffer::SPtr security;
        expect(container->CreateAsyncCreateLogStreamContext(create) == STATUS_SUCCESS) << fatal;
        expect(SyncAwait(create->CreateLogStreamAsync(KtlLogStreamId(id), KtlLogInformation::KtlLogDefaultStreamType(),
            nullptr, path("stream"), security, 65536, size, 1024 * 1024,
            KtlLogContainer::AsyncCreateLogStreamContext::FlagSparseFile, stream, nullptr)) == STATUS_SUCCESS) << fatal;
    }
    {
        KtlLogStream::AsyncWriteContext::SPtr write;
        expect(stream->CreateAsyncWriteContext(write) == STATUS_SUCCESS) << fatal;
        KIoBuffer::SPtr metadata, data;
        void* bytes = nullptr;
        expect(KIoBuffer::CreateSimple(4096, metadata, bytes, allocator) == STATUS_SUCCESS) << fatal;
        auto reserved = stream->QueryReservedMetadataSize();
        expect(reserved < metadata->QuerySize()) << fatal;
        std::memset(bytes, 0, metadata->QuerySize());
        static_cast<std::byte*>(bytes)[reserved] = std::byte{42};
        expect(KIoBuffer::CreateSimple(4096, data, bytes, allocator) == STATUS_SUCCESS) << fatal;
        std::memset(bytes, 0x5a, data->QuerySize());
        expect(SyncAwait(write->WriteAsync(KtlLogAsn(7), 3, reserved + 1, metadata, data, 0, nullptr)) == STATUS_SUCCESS) << fatal;
    }

    auto startWait = [](Notification& wait, std::uint64_t threshold, KSynchronizer& done) {
        wait.StartWaitForNotification(Notification::LogSpaceUtilization, threshold, nullptr, done);
        // This callback runs in the wait's apartment after OnStart has registered it.
        KSynchronizer registered;
        expect(wait.CallbackAsyncContext(KTL_TAG_TEST, registered) == STATUS_PENDING) << fatal;
        expect(registered.WaitForCompletion() == STATUS_SUCCESS) << fatal;
    };

    Notification::SPtr wait, higher;
    KSynchronizer done, closed;
    expect(stream->CreateAsyncStreamNotificationContext(wait) == STATUS_SUCCESS) << fatal;
    expect(stream->CreateAsyncStreamNotificationContext(higher) == STATUS_SUCCESS) << fatal;
    startWait(*wait, 90, done);
    expect(wait->Cancel()) << fatal;
    expect(done.WaitForCompletion() == STATUS_CANCELLED) << fatal;

    wait->Reuse();
    startWait(*higher, 95, closed);
    startWait(*wait, 90, done);
    static_cast<KtlLogStreamKernel&>(*stream).CheckThresholdContexts(90);
    expect(done.WaitForCompletion() == STATUS_SUCCESS) << fatal;
    expect(higher->Status() == STATUS_PENDING);
    expect(SyncAwait(stream->CloseAsync(nullptr)) == STATUS_SUCCESS) << fatal;
    expect(closed.WaitForCompletion() == STATUS_CANCELLED) << fatal;
    higher.Reset();
    wait.Reset();
    stream.Reset();
    expect(SyncAwait(container->CloseAsync(nullptr)) == STATUS_SUCCESS) << fatal;
    container.Reset();
    {
        KtlLogManager::AsyncOpenLogContainer::SPtr open;
        expect(manager.CreateAsyncOpenLogContainerContext(open) == STATUS_SUCCESS) << fatal;
        expect(SyncAwait(open->OpenLogContainerAsync(*containerPath, containerId, nullptr, container)) == STATUS_SUCCESS) << fatal;
    }
    {
        KtlLogContainer::AsyncOpenLogStreamContext::SPtr open;
        expect(container->CreateAsyncOpenLogStreamContext(open) == STATUS_SUCCESS) << fatal;
        std::uint32_t maxMetadata = 0;
        expect(SyncAwait(open->OpenLogStreamAsync(KtlLogStreamId(id), &maxMetadata, stream, nullptr)) == STATUS_SUCCESS) << fatal;
        expect(maxMetadata == 65536);
        CheckRecordQueries(*stream, allocator);
        KtlLogStream::AsyncReadContext::SPtr read;
        expect(stream->CreateAsyncReadContext(read) == STATUS_SUCCESS) << fatal;
        KIoBuffer::SPtr metadata, data;
        std::uint64_t version = 0;
        std::uint32_t length = 0;
        read->StartRead(KtlLogAsn(7), &version, length, metadata, data, nullptr, done);
        expect(done.WaitForCompletion() == STATUS_SUCCESS) << fatal;
        auto reserved = stream->QueryReservedMetadataSize();
        expect(version == 3 && length == reserved + 1);
        expect(metadata && metadata->First() && metadata->First()->QuerySize() > reserved) << fatal;
        expect(static_cast<std::byte const*>(metadata->First()->GetBuffer())[reserved] == std::byte{42});
        expect(data && data->QuerySize() == 4096 && data->First()->QuerySize() == 4096) << fatal;
        auto bytes = static_cast<std::byte const*>(data->First()->GetBuffer());
        expect(std::all_of(bytes, bytes + 4096, [](auto value) { return value == std::byte{0x5a}; }));
    }
    expect(SyncAwait(stream->CloseAsync(nullptr)) == STATUS_SUCCESS) << fatal;
    stream.Reset();
    expect(SyncAwait(container->CloseAsync(nullptr)) == STATUS_SUCCESS) << fatal;
    container.Reset();
    KtlLogManager::AsyncDeleteLogContainer::SPtr remove;
    expect(manager.CreateAsyncDeleteLogContainerContext(remove) == STATUS_SUCCESS) << fatal;
    expect(SyncAwait(remove->DeleteLogContainerAsync(*containerPath, containerId, nullptr)) == STATUS_SUCCESS) << fatal;
    expect(!std::filesystem::exists(directory.file("container")));
    expect(!std::filesystem::exists(directory.file("stream")));
}

static void CheckManager(KAllocator& allocator)
{
    KtlLogManager::SPtr manager;
    auto status = KtlLogManager::CreateInproc(KTL_TAG_TEST, allocator, manager);
    expect(ktl::status::succeeded(status) && manager) << fatal;
    expect(ktl::SyncAwait(manager->OpenLogManagerAsync(nullptr)) == ktl::status::success) << fatal;
    {
        KtlLogManager::AsyncConfigureContext::SPtr query;
        expect(manager->CreateAsyncConfigureContext(query) == ktl::status::success) << fatal;
        KSynchronizer done;
        KBuffer::SPtr buffer;
        std::uint32_t result = 0;
        query->StartConfigure(KtlLogManager::QueryMemoryThrottleUsage, nullptr, result, buffer, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::success) << fatal;

        // Preserve the original query payload layout.
        using Usage = KtlLogManager::MemoryThrottleUsage;
        static_assert(sizeof(Usage) == 96 && offsetof(Usage, IsUnderMemoryPressure) == 88);
        expect(buffer && buffer->QuerySize() == sizeof(Usage)) << fatal;
        auto const& usage = *static_cast<Usage const*>(buffer->GetBuffer());
        expect(usage.CurrentAllocations == 0 && usage.IsUnderMemoryPressure == 0);
        expect(usage.ConfiguredLimits.SharedLogThrottleLimit ==
                   KtlLogManager::MemoryThrottleLimits::_DefaultSharedLogThrottleLimit);
    }
    CheckContainerAndNotifications(*manager, allocator);
    expect(ktl::SyncAwait(manager->CloseLogManagerAsync(nullptr)) == ktl::status::success) << fatal;
    manager.Reset();
}

namespace
{
    const boost::ut::suite<"KtlLoggerShimUnify"> tests = []
    {
        using namespace boost::ut;
        "KtlLoggerShimUnify/IdOrder"_test = [] { CheckIdOrder(); };
        "KtlLoggerShimUnify/LogicalRecord"_test = [] { CheckLogicalRecord(KtlSystem::GlobalNonPagedAllocator()); };
        "KtlLoggerShimUnify/ServiceQueue"_test = [] { CheckServiceQueue(KtlSystem::GlobalNonPagedAllocator()); };
        "KtlLoggerShimUnify/MetadataCopies"_test = [] {
            KtlTestDirectory directory;
            CheckMetadataCopies(KtlSystem::GlobalNonPagedAllocator(), directory.file("metadata"), directory.path("metadata"));
        };
        "KtlLoggerShimUnify/ContainerLifecycle"_test = [] { CheckManager(KtlSystem::GlobalNonPagedAllocator()); };
    };
}
