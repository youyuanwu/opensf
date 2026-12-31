#pragma once

#include <linux/fiemap.h>
#include <shared_mutex>
#include <span>
#include <vector>
#include <ktl.h>
#include <KxmFile.h>

import opensf.os.file;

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
        ktl::StatusCode Flush() { return kxm_.Flush(); }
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

        // KXM borrows the descriptor and must release its token first.
        opensf::os::file file_;
        KxmFile kxm_;
        std::shared_mutex mappingLock_;
        std::vector<fiemap_extent> mapping_;
    };
}
