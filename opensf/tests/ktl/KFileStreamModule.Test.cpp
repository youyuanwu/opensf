import std;
import boost.ut;
import opensf.ktl.filestream;

void CheckFileStream(std::wstring_view path)
{
    using boost::ut::expect;
    using boost::ut::fatal;
    using ktl::SyncAwait;
    using ktl::io::KFileStream;
    using ktl::io::KStream;
    constexpr auto success = ktl::status::success;
    constexpr auto block = KBlockFile::BlockSize;
    constexpr auto length = block + 17;
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();

    auto open = [&](KBlockFile::CreateDisposition disposition) {
        KBlockFile::SPtr file;
        expect(SyncAwait(KBlockFile::CreateAsync(path, false, disposition, KBlockFile::eAlwaysUseFileSystem,
            file, nullptr, allocator)) == success) << fatal;
        KFileStream::SPtr stream;
        expect(KFileStream::Create(stream, allocator) == success) << fatal;
        expect(SyncAwait(stream->OpenAsync(*file, block, block)) == success) << fatal;
        // Only the interface pointer and the stream's own file reference survive.
        return KStream::SPtr(stream.RawPtr());
    };

    KBuffer::SPtr source, target;
    expect(KBuffer::Create(length + 3, source, allocator) == success) << fatal;
    expect(KBuffer::Create(length + 5, target, allocator) == success) << fatal;
    auto bytes = static_cast<std::byte*>(source->GetBuffer());
    for (unsigned i = 0; i < source->QuerySize(); ++i) { bytes[i] = std::byte(i % 251); }
    auto stream = open(KBlockFile::eCreateNew);
    expect(SyncAwait(stream->WriteAsync(*source, 3, length)) == success) << fatal;
    expect(stream->Position == length && stream->Length == length);
    expect(SyncAwait(stream->CloseAsync()) == success) << fatal;
    expect(SyncAwait(stream->FlushAsync()) == K_STATUS_API_CLOSED);
    stream.Reset();

    stream = open(KBlockFile::eOpenExisting);
    expect(stream->Length == length && stream->Position == 0);
    stream->Position = 1;
    std::uint32_t read = 0;
    auto status = SyncAwait(stream->ReadAsync(*target, read, 5));
    expect(status == success) << status << fatal;
    expect(read == length - 1 && stream->Position == length) << fatal;
    expect(std::memcmp(static_cast<std::byte*>(target->GetBuffer()) + 5, bytes + 4, read) == 0);
    expect(SyncAwait(stream->ReadAsync(*target, read)) == success && read == 0);
    expect(SyncAwait(stream->CloseAsync()) == success);
}
