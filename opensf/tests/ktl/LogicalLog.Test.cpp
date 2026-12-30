#include "data/logicallog/FileLogicalLog.h"
#include "serialization/inc/Serialization.h"
#include "ktllogger/SharedLogSettings.h"
#include <cstring>
#include <filesystem>

static void CheckSettings()
{
    auto settings = std::make_unique<KtlLogManager::SharedLogContainerSettings>();
    settings->Path[0] = L'A';
    settings->Path[510] = L'\u03a9';
    settings->DiskId = {1, 2, 3, {4}};
    settings->LogContainerId = KGuid(5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
    settings->LogSize = 1LL << 34;
    settings->MaximumNumberStreams = 4096;
    settings->MaximumRecordSize = 65536;
    settings->Flags = KtlLogManager::FlagSparseFile;
    KtlLogger::SharedLogSettings original(std::move(settings)), restored;

    Serialization::IFabricSerializableStream* raw = nullptr;
    KInvariant(Serialization::FabricSerializableStream::Create(&raw) == ktl::status::success);
    Serialization::IFabricSerializableStreamUPtr stream(raw);
    KInvariant(stream->WriteSerializable(&original) == ktl::status::success);
    KInvariant(stream->SeekToBegin() == ktl::status::success);
    KInvariant(stream->ReadSerializable(&restored) == ktl::status::success);

    auto const& from = original.Settings;
    auto const& to = restored.Settings;
    // The wire path is the entire 512-unit array, including data after the first null.
    KInvariant(std::memcmp(from.Path, to.Path, sizeof(from.Path)) == 0);
    KInvariant(from.DiskId == to.DiskId && from.LogContainerId == to.LogContainerId);
    KInvariant(from.LogSize == to.LogSize && from.MaximumNumberStreams == to.MaximumNumberStreams);
    KInvariant(from.MaximumRecordSize == to.MaximumRecordSize && from.Flags == to.Flags);
}

static void CheckFileLog(KAllocator& allocator)
{
    using namespace Data::Log;
    using ktl::SyncAwait;
    char directory[] = "logical-log-XXXXXX";
    KInvariant(mkdtemp(directory));
    KFinally([&] { std::filesystem::remove_all(directory); });
    auto path = Utf8To16((std::filesystem::absolute(directory) / "log").native());
    KWString name(allocator, path.c_str());
    FileLogicalLog::SPtr log;
    KInvariant(FileLogicalLog::Create(allocator, log) == ktl::status::success);
    KInvariant(SyncAwait(log->OpenAsync(name)) == ktl::status::success);
    KBuffer::SPtr buffer;
    KInvariant(KBuffer::Create(4, buffer, allocator) == ktl::status::success);
    std::memcpy(buffer->GetBuffer(), "data", 4);
    KInvariant(SyncAwait(log->AppendAsync(*buffer, -1, 1)) == ktl::status::invalid_parameter_2);
    KInvariant(SyncAwait(log->AppendAsync(*buffer, 1, 3)) == ktl::status::success);
    KInvariant(SyncAwait(log->FlushAsync()) == ktl::status::success);
    KInvariant(log->IsFunctional && log->Length == 3);
    ILogicalLogReadStream::SPtr reader;
    KInvariant(log->CreateReadStream(reader, 0) == ktl::status::success);
    std::uint32_t read = 0;
    KInvariant(SyncAwait(reader->ReadAsync(*buffer, read)) == ktl::status::success);
    KInvariant(read == 3 && std::memcmp(buffer->GetBuffer(), "ata", 3) == 0);
    KInvariant(SyncAwait(reader->CloseAsync()) == ktl::status::success);
    KInvariant(SyncAwait(log->CloseAsync(ktl::CancellationToken::None)) == ktl::status::success);
}

int main()
{
    KInvariant(KtlSystem::Initialize() == ktl::status::success);
    CheckSettings();
    CheckFileLog(KtlSystem::GlobalNonPagedAllocator());
    KtlSystem::Shutdown();
}
