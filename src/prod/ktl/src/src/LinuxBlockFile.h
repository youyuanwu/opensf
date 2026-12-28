#pragma once

#include <atomic>
#include <linux/fiemap.h>
#include <shared_mutex>
#include <span>
#include <vector>
#include <ktl.h>
#include <KXMApi.h>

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
                      KBlockFile::CreateOptions options, bool sparse, bool writeThrough, ULONGLONG& size);
        void Close();
        HANDLE CompletionHandle() const { return file_.load(); }
        NTSTATUS UseFileSystem();
        NTSTATUS Submit(KBlockFile::TransferType type, ULONGLONG offset, std::span<KXMFileOffset> buffers,
                        OVERLAPPED& completion);
        NTSTATUS Flush();
        NTSTATUS Resize(ULONGLONG oldSize, ULONGLONG newSize, bool sparse, KAllocator& allocator);
        NTSTATUS GetEndOfFile(LONGLONG& size);
        NTSTATUS SetEndOfFile(LONGLONG size);
        NTSTATUS Trim(ULONGLONG start, ULONGLONG end);
        NTSTATUS QueryAllocations(ULONGLONG start, ULONGLONG length, std::vector<KBlockFile::AllocatedRange>& results);

    private:
        NTSTATUS RefreshMapping(ULONGLONG size);
        NTSTATUS SubmitDirect(HANDLE file, KBlockFile::TransferType type, ULONGLONG offset,
                              std::span<KXMFileOffset> buffers, OVERLAPPED& completion);

        int fd_ = -1;
        HANDLE device_ = INVALID_HANDLE_VALUE;
        std::atomic<HANDLE> file_{nullptr};
        bool filesystem_ = false;
        bool writeThrough_ = false;
        std::shared_mutex mappingLock_;
        std::vector<fiemap_extent> mapping_;
    };
}
