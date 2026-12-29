#pragma once

#include <atomic>
#include <linux/fiemap.h>
#include <shared_mutex>
#include <span>
#include <vector>
#include <ktl.h>
#include <KxmDevice.h>

namespace ktl
{
    class LinuxBlockFile final
    {
    public:
        LinuxBlockFile() = default;
        LinuxBlockFile(const LinuxBlockFile&) = delete;
        LinuxBlockFile& operator=(const LinuxBlockFile&) = delete;
        ~LinuxBlockFile() { Close(); }

        NTSTATUS Open(std::wstring_view name, KBlockFile::CreateDisposition disposition,
                      KBlockFile::CreateOptions options, bool sparse, bool writeThrough, std::uint64_t& size);
        void Close();
        HANDLE CompletionHandle() const { return file_.load(); }
        NTSTATUS UseFileSystem();
        NTSTATUS Submit(KBlockFile::TransferType type, std::uint64_t offset, std::span<KXMFileOffset> buffers,
                        OVERLAPPED& completion);
        NTSTATUS Flush();
        NTSTATUS Resize(std::uint64_t oldSize, std::uint64_t newSize, bool sparse, KAllocator& allocator);
        NTSTATUS GetEndOfFile(std::int64_t& size);
        NTSTATUS SetEndOfFile(std::int64_t size);
        NTSTATUS Trim(std::uint64_t start, std::uint64_t end);
        NTSTATUS QueryAllocations(std::uint64_t start, std::uint64_t length, std::vector<KBlockFile::AllocatedRange>& results);

    private:
        NTSTATUS RefreshMapping(std::uint64_t size);
        NTSTATUS SubmitDirect(HANDLE file, KBlockFile::TransferType type, std::uint64_t offset,
                              std::span<KXMFileOffset> buffers, OVERLAPPED& completion);

        int fd_ = -1;
        KxmDevice device_;
        std::atomic<HANDLE> file_{nullptr};
        bool filesystem_ = false;
        bool writeThrough_ = false;
        std::shared_mutex mappingLock_;
        std::vector<fiemap_extent> mapping_;
    };
}
