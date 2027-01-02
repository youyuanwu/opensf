#include <cstddef>
#include "KtlTestDirectory.h"

import std;
import boost.ut;
import opensf.ktl.logger.shim;
import opensf.ktl.scope_exit;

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

static void CheckTableOwnership(KAllocator& allocator)
{
    GlobalTable<AliasToStreamEntry, KString::CSPtr> table(allocator, KTL_TAG_TEST);
    KString::SPtr name;
    expect(KString::Create(name, allocator, L"entry") == ktl::status::success) << fatal;
    KString::CSPtr key = name.RawPtr();
    KtlLogStreamId first, second;
    second.GetReference().CreateNew();
    AliasToStreamEntry::SPtr original = new (KTL_TAG_TEST, allocator) AliasToStreamEntry(first);
    AliasToStreamEntry::SPtr replacement = new (KTL_TAG_TEST, allocator) AliasToStreamEntry(second);
    expect(original && replacement) << fatal;
    expect(table.AddObject(original, key) == ktl::status::success) << fatal;
    original.Reset();
    expect(table.AddObject(replacement, key) == ktl::status::object_name_collision);
    AliasToStreamEntry::SPtr found;
    expect(table.LookupObject(found, key) == ktl::status::success && found->GetStreamId() == first);
    expect(table.AddOrUpdateObject(replacement, key) == ktl::status::success);
    replacement.Reset();
    expect(table.RemoveObject(found, key) == ktl::status::success && found->GetStreamId() == second);
    expect(table.AddOrUpdateObject(found, key) == ktl::status::success);
    table.Clear();
    expect(table.LookupObject(found, key) == ktl::status::not_found);
}

static void ConfigureSharedLog(KtlLogManager& manager, KAllocator& allocator, std::wstring const& alternatePath)
{
    using Settings = KtlLogManager::SharedLogContainerSettings;
    KtlLogManager::AsyncConfigureContext::SPtr configure;
    expect(manager.CreateAsyncConfigureContext(configure) == ktl::status::success) << fatal;
    KBuffer::SPtr input, output;
    expect(KBuffer::Create(sizeof(Settings), input, allocator) == ktl::status::success) << fatal;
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
    expect(apply() == ktl::status::invalid_parameter) << fatal;
    configure->Reuse();
    settings->LogSize = Settings::_DefaultLogSizeMin;
    expect(apply() == ktl::status::success) << fatal;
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
        expect(KString::Create(result, allocator, value.c_str()) == ktl::status::success) << fatal;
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
        expect(manager.CreateAsyncCreateLogContainerContext(create) == ktl::status::success) << fatal;
        expect(SyncAwait(create->CreateLogContainerAsync(*containerPath, containerId,
            size, 4, 1024 * 1024, KtlLogManager::FlagSparseFile, container, nullptr)) == ktl::status::success) << fatal;
    }
    expect(std::filesystem::exists(directory.file("container")));
    expect(!std::filesystem::exists(directory.file("alternate")));
    KArray<KtlLogStreamId> streams(allocator);
    KtlLogContainer::AsyncEnumerateStreamsContext::SPtr enumerate;
    expect(container->CreateAsyncEnumerateStreamsContext(enumerate) == ktl::status::success) << fatal;
    expect(SyncAwait(enumerate->EnumerateStreamsAsync(streams, nullptr)) == ktl::status::success) << fatal;
    expect(streams.Count() == 0);
    KGuid id;
    id.CreateNew();
    KtlLogStream::SPtr stream;
    {
        KtlLogContainer::AsyncCreateLogStreamContext::SPtr create;
        KBuffer::SPtr security;
        expect(container->CreateAsyncCreateLogStreamContext(create) == ktl::status::success) << fatal;
        expect(SyncAwait(create->CreateLogStreamAsync(KtlLogStreamId(id), KtlLogInformation::KtlLogDefaultStreamType(),
            nullptr, path("stream"), security, 65536, size, 1024 * 1024,
            KtlLogContainer::AsyncCreateLogStreamContext::FlagSparseFile, stream, nullptr)) == ktl::status::success) << fatal;
    }
    enumerate->Reuse();
    expect(SyncAwait(enumerate->EnumerateStreamsAsync(streams, nullptr)) == ktl::status::success) << fatal;
    expect(streams.Count() == 1 && streams[0].Get() == id);
    enumerate.Reset();
    KString::SPtr name;
    expect(KString::Create(name, allocator, L"primary") == ktl::status::success) << fatal;
    KString::CSPtr alias = name.RawPtr();
    {
        KtlLogContainer::AsyncAssignAliasContext::SPtr assign;
        expect(container->CreateAsyncAssignAliasContext(assign) == ktl::status::success) << fatal;
        expect(SyncAwait(assign->AssignAliasAsync(alias, KtlLogStreamId(id), nullptr)) == ktl::status::success) << fatal;
    }
    {
        KtlLogStream::AsyncWriteContext::SPtr write;
        expect(stream->CreateAsyncWriteContext(write) == ktl::status::success) << fatal;
        KIoBuffer::SPtr metadata, data;
        void* bytes = nullptr;
        expect(KIoBuffer::CreateSimple(4096, metadata, bytes, allocator) == ktl::status::success) << fatal;
        auto reserved = stream->QueryReservedMetadataSize();
        expect(reserved < metadata->QuerySize()) << fatal;
        std::memset(bytes, 0, metadata->QuerySize());
        static_cast<std::byte*>(bytes)[reserved] = std::byte{42};
        expect(KIoBuffer::CreateSimple(4096, data, bytes, allocator) == ktl::status::success) << fatal;
        std::memset(bytes, 0x5a, data->QuerySize());
        expect(SyncAwait(write->WriteAsync(KtlLogAsn(7), 3, reserved + 1, metadata, data, 0, nullptr)) == ktl::status::success) << fatal;
    }

    auto startWait = [](Notification& wait, std::uint64_t threshold, KSynchronizer& done) {
        wait.StartWaitForNotification(Notification::LogSpaceUtilization, threshold, nullptr, done);
        // This callback runs in the wait's apartment after OnStart has registered it.
        KSynchronizer registered;
        expect(wait.CallbackAsyncContext(KTL_TAG_TEST, registered) == ktl::status::pending) << fatal;
        expect(registered.WaitForCompletion() == ktl::status::success) << fatal;
    };

    Notification::SPtr wait, higher;
    KSynchronizer done, closed;
    expect(stream->CreateAsyncStreamNotificationContext(wait) == ktl::status::success) << fatal;
    expect(stream->CreateAsyncStreamNotificationContext(higher) == ktl::status::success) << fatal;
    startWait(*wait, 90, done);
    expect(wait->Cancel()) << fatal;
    expect(done.WaitForCompletion() == ktl::status::cancelled) << fatal;

    wait->Reuse();
    startWait(*higher, 95, closed);
    startWait(*wait, 90, done);
    static_cast<KtlLogStreamKernel&>(*stream).CheckThresholdContexts(90);
    expect(done.WaitForCompletion() == ktl::status::success) << fatal;
    expect(higher->Status() == ktl::status::pending);
    expect(SyncAwait(stream->CloseAsync(nullptr)) == ktl::status::success) << fatal;
    expect(closed.WaitForCompletion() == ktl::status::cancelled) << fatal;
    higher.Reset();
    wait.Reset();
    stream.Reset();
    expect(SyncAwait(container->CloseAsync(nullptr)) == ktl::status::success) << fatal;
    container.Reset();
    {
        KtlLogManager::AsyncOpenLogContainer::SPtr open;
        expect(manager.CreateAsyncOpenLogContainerContext(open) == ktl::status::success) << fatal;
        expect(SyncAwait(open->OpenLogContainerAsync(*containerPath, containerId, nullptr, container)) == ktl::status::success) << fatal;
    }
    {
        KtlLogContainer::AsyncResolveAliasContext::SPtr resolve;
        KtlLogContainer::AsyncRemoveAliasContext::SPtr remove;
        expect(container->CreateAsyncResolveAliasContext(resolve) == ktl::status::success) << fatal;
        expect(container->CreateAsyncRemoveAliasContext(remove) == ktl::status::success) << fatal;
        KtlLogStreamId found;
        expect(SyncAwait(resolve->ResolveAliasAsync(alias, &found, nullptr)) == ktl::status::success && found.Get() == id) << fatal;
        expect(SyncAwait(remove->RemoveAliasAsync(alias, nullptr)) == ktl::status::success) << fatal;
        resolve->Reuse();
        expect(SyncAwait(resolve->ResolveAliasAsync(alias, &found, nullptr)) == ktl::status::not_found);
    }
    {
        KtlLogContainer::AsyncOpenLogStreamContext::SPtr open;
        expect(container->CreateAsyncOpenLogStreamContext(open) == ktl::status::success) << fatal;
        std::uint32_t maxMetadata = 0;
        expect(SyncAwait(open->OpenLogStreamAsync(KtlLogStreamId(id), &maxMetadata, stream, nullptr)) == ktl::status::success) << fatal;
        expect(maxMetadata == 65536);
        CheckRecordQueries(*stream, allocator);
        KtlLogStream::AsyncReadContext::SPtr read;
        expect(stream->CreateAsyncReadContext(read) == ktl::status::success) << fatal;
        KIoBuffer::SPtr metadata, data;
        std::uint64_t version = 0;
        std::uint32_t length = 0;
        read->StartRead(KtlLogAsn(7), &version, length, metadata, data, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::success) << fatal;
        auto reserved = stream->QueryReservedMetadataSize();
        expect(version == 3 && length == reserved + 1);
        expect(metadata && metadata->First() && metadata->First()->QuerySize() > reserved) << fatal;
        expect(static_cast<std::byte const*>(metadata->First()->GetBuffer())[reserved] == std::byte{42});
        expect(data && data->QuerySize() == 4096 && data->First()->QuerySize() == 4096) << fatal;
        auto bytes = static_cast<std::byte const*>(data->First()->GetBuffer());
        expect(std::all_of(bytes, bytes + 4096, [](auto value) { return value == std::byte{0x5a}; }));
    }
    expect(SyncAwait(stream->CloseAsync(nullptr)) == ktl::status::success) << fatal;
    stream.Reset();
    expect(SyncAwait(container->CloseAsync(nullptr)) == ktl::status::success) << fatal;
    container.Reset();
    KtlLogManager::AsyncDeleteLogContainer::SPtr remove;
    expect(manager.CreateAsyncDeleteLogContainerContext(remove) == ktl::status::success) << fatal;
    expect(SyncAwait(remove->DeleteLogContainerAsync(*containerPath, containerId, nullptr)) == ktl::status::success) << fatal;
    expect(!std::filesystem::exists(directory.file("container")));
    expect(!std::filesystem::exists(directory.file("stream")));
}

static void CheckSharedManager(KAllocator& allocator)
{
    using ktl::SyncAwait;
    auto& system = allocator.GetKtlSystem();
    auto create = [&] {
        KtlLogManager::SPtr manager;
        auto status = KtlLogManager::CreateInproc(KTL_TAG_TEST, allocator, manager);
        expect(ktl::status::succeeded(status) && manager) << fatal;
        return manager;
    };
    {
        KBuffer::SPtr other;
        expect(KBuffer::Create(16, other, allocator) == ktl::status::success) << fatal;
        expect(system.RegisterGlobalObject(L"OVERLAY_MANAGER", *other) == ktl::status::success) << fatal;
        ktl::ScopeExit cleanup([&] { system.UnregisterGlobalObject(L"OVERLAY_MANAGER"); });
        auto manager = create();
        expect(SyncAwait(manager->OpenLogManagerAsync(nullptr)) == ktl::status::object_type_mismatch);
        expect(system.GetGlobalObjectSharedBase(L"OVERLAY_MANAGER").RawPtr() == other.RawPtr());
    }

    auto first = create();
    auto second = create();
    expect(SyncAwait(first->OpenLogManagerAsync(nullptr)) == ktl::status::success) << fatal;
    auto registered = system.GetGlobalObjectSharedBase(L"OVERLAY_MANAGER");
    expect(registered != nullptr) << fatal;
    expect(SyncAwait(second->OpenLogManagerAsync(nullptr)) == ktl::status::success) << fatal;
    expect(SyncAwait(first->CloseLogManagerAsync(nullptr)) == ktl::status::success) << fatal;
    expect(system.GetGlobalObjectSharedBase(L"OVERLAY_MANAGER") == registered);
    expect(SyncAwait(second->CloseLogManagerAsync(nullptr)) == ktl::status::success) << fatal;
    expect(!system.GetGlobalObjectSharedBase(L"OVERLAY_MANAGER"));
}

static void CheckFailedRegistration(KAllocator& allocator)
{
    struct FailingAllocator final : KtlCoreNonPageAlignedAllocator
    {
        FailingAllocator() : KtlCoreNonPageAlignedAllocator(nullptr) {}
        KtlSystem& GetKtlSystem() override { return KtlSystem::GetDefaultKtlSystem(); }

        void* AllocWithTag(std::size_t size, std::uint32_t tag) override
        {
            if (tag == KTL_TAG_ASYNC_SERVICE && failStart.exchange(false)) { return nullptr; }
            if (tag == KTL_TAG_TEST && size == KAllocatorSupport::AllocationBlockOverhead + sizeof(ThrottledKIoBufferAllocator))
            {
                opening.SetEvent();
                resume.WaitUntilSet();
                return nullptr;
            }
            return KtlCoreNonPageAlignedAllocator::AllocWithTag(size, tag);
        }

        std::atomic<bool> failStart{true};
        KEvent opening;
        KEvent resume;
    };

    // Keep the allocator alive through the service's final callback unwind.
    static FailingAllocator failing;
    auto& system = allocator.GetKtlSystem();
    expect(FileObjectTable::CreateAndRegisterOverlayManager(failing, KTL_TAG_TEST) == ktl::status::insufficient_resources);
    expect(!system.GetGlobalObjectSharedBase(L"OVERLAY_MANAGER"));

    auto first = std::async(std::launch::async, [&] {
        return FileObjectTable::CreateAndRegisterOverlayManager(failing, KTL_TAG_TEST);
    });
    auto const opening = failing.opening.WaitUntilSet(5000);
    if (!opening) { failing.resume.SetEvent(); }
    expect(opening) << fatal;

    OverlayManager::SPtr joined;
    auto second = FileObjectTable::CreateAndRegisterOverlayManagerAsync(allocator, KTL_TAG_TEST, joined);
    bool const waiting = !second.IsReady();
    failing.resume.SetEvent();
    expect(waiting);
    expect(first.get() == ktl::status::insufficient_resources);
    expect(ktl::SyncAwait(second) == ktl::status::insufficient_resources && !joined);
    expect(!system.GetGlobalObjectSharedBase(L"OVERLAY_MANAGER"));

    expect(FileObjectTable::CreateAndRegisterOverlayManager(allocator, KTL_TAG_TEST) == ktl::status::success) << fatal;
    expect(FileObjectTable::StopAndUnregisterOverlayManager(allocator) == ktl::status::success);
    expect(!system.GetGlobalObjectSharedBase(L"OVERLAY_MANAGER"));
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
        "KtlLoggerShimUnify/TableOwnership"_test = [] { CheckTableOwnership(KtlSystem::GlobalNonPagedAllocator()); };
        "KtlLoggerShimUnify/SharedManager"_test = [] { CheckSharedManager(KtlSystem::GlobalNonPagedAllocator()); };
        "KtlLoggerShimUnify/FailedRegistration"_test = [] { CheckFailedRegistration(KtlSystem::GlobalNonPagedAllocator()); };
        "KtlLoggerShimUnify/LogicalRecord"_test = [] { CheckLogicalRecord(KtlSystem::GlobalNonPagedAllocator()); };
        "KtlLoggerShimUnify/ServiceQueue"_test = [] { CheckServiceQueue(KtlSystem::GlobalNonPagedAllocator()); };
        "KtlLoggerShimUnify/MetadataCopies"_test = [] {
            KtlTestDirectory directory;
            CheckMetadataCopies(KtlSystem::GlobalNonPagedAllocator(), directory.file("metadata"), directory.path("metadata"));
        };
        "KtlLoggerShimUnify/ContainerLifecycle"_test = [] { CheckManager(KtlSystem::GlobalNonPagedAllocator()); };
    };
}
