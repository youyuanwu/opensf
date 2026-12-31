#pragma once

#include <shared_mutex>
#include <span>
#include <vector>
#include <ktl.h>
#include <KxmFile.h>

import opensf.os.block_file;

namespace ktl
{
    class LinuxBlockFile final
    {
    public:
        LinuxBlockFile() = default;
        LinuxBlockFile(const LinuxBlockFile&) = delete;
        LinuxBlockFile& operator=(const LinuxBlockFile&) = delete;

        ktl::StatusCode Open(std::wstring_view name, KBlockFile::CreateDisposition disposition,
                      KBlockFile::CreateOptions options, bool sparse, bool writeThrough, std::uint64_t& size);
        void Close();
        void* CompletionHandle() const { return kxm_.Token(); }
        ktl::StatusCode UseFileSystem() { return kxm_.UseFileSystem(Descriptor()); }
        ktl::StatusCode Submit(KBlockFile::TransferType type, std::uint64_t offset, std::span<KxmFile::Fragment> buffers,
                        IoRequest& completion);
        ktl::StatusCode SubmitFlush(void* context, KxmFile::FlushCompletion done)
        {
            return kxm_.SubmitFlush(context, done);
        }
        ktl::StatusCode Resize(std::uint64_t oldSize, std::uint64_t newSize, bool sparse, KAllocator& allocator);
        ktl::StatusCode GetEndOfFile(std::int64_t& size);
        ktl::StatusCode SetEndOfFile(std::int64_t size);
        ktl::StatusCode Trim(std::uint64_t start, std::uint64_t end);
        ktl::StatusCode QueryAllocations(std::uint64_t start, std::uint64_t length, std::vector<KBlockFile::AllocatedRange>& results);

    private:
        int Descriptor() const { return static_cast<int>(file_.native_handle()); }
        ktl::StatusCode RefreshMapping(std::uint64_t size);
        ktl::StatusCode SubmitDirect(KBlockFile::TransferType type, std::uint64_t offset,
                              std::span<KxmFile::Fragment> buffers, IoRequest& completion);

        // Release the KXM token before closing the original file.
        opensf::os::file file_;
        KxmFile kxm_;
        std::shared_mutex mappingLock_;
        std::vector<opensf::os::file_extent> mapping_;
    };
}
