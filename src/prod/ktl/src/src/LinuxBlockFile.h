#pragma once

#include <linux/fiemap.h>
#include <shared_mutex>
#include <span>
#include <vector>
#include <ktl.h>
#include <KxmFile.h>

namespace ktl
{
    class LinuxBlockFile final
    {
    public:
        LinuxBlockFile() = default;
        LinuxBlockFile(const LinuxBlockFile&) = delete;
        LinuxBlockFile& operator=(const LinuxBlockFile&) = delete;
        ~LinuxBlockFile() { Close(); }

        ktl::StatusCode Open(std::wstring_view name, KBlockFile::CreateDisposition disposition,
                      KBlockFile::CreateOptions options, bool sparse, bool writeThrough, std::uint64_t& size);
        void Close();
        void* CompletionHandle() const { return file_.Token(); }
        ktl::StatusCode UseFileSystem() { return file_.UseFileSystem(fd_); }
        ktl::StatusCode Submit(KBlockFile::TransferType type, std::uint64_t offset, std::span<KxmFile::Fragment> buffers,
                        IoRequest& completion);
        ktl::StatusCode Flush() { return file_.Flush(); }
        ktl::StatusCode Resize(std::uint64_t oldSize, std::uint64_t newSize, bool sparse, KAllocator& allocator);
        ktl::StatusCode GetEndOfFile(std::int64_t& size);
        ktl::StatusCode SetEndOfFile(std::int64_t size);
        ktl::StatusCode Trim(std::uint64_t start, std::uint64_t end);
        ktl::StatusCode QueryAllocations(std::uint64_t start, std::uint64_t length, std::vector<KBlockFile::AllocatedRange>& results);

    private:
        ktl::StatusCode RefreshMapping(std::uint64_t size);
        ktl::StatusCode SubmitDirect(KBlockFile::TransferType type, std::uint64_t offset,
                              std::span<KxmFile::Fragment> buffers, IoRequest& completion);

        int fd_ = -1;
        KxmFile file_;
        std::shared_mutex mappingLock_;
        std::vector<fiemap_extent> mapping_;
    };
}
