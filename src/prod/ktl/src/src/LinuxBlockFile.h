#pragma once

#include <mutex>
#include <optional>
#include <span>
#include <vector>
#include <ktl.h>
#include <KxmFile.h>
#include "KtlAsyncFile.h"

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
                      KBlockFile::CreateOptions options, bool writeThrough, std::uint64_t& size);
        void Close();
        bool IsOpen();
        void* QueryFileHandle();
        static constexpr std::uint32_t MaxIoSize = 1024 * 1024;
        static constexpr auto MaxBuffers = MaxIoSize / KBlockFile::BlockSize;
        using Completion = void (*)(void*, ktl::StatusCode);
        ktl::StatusCode Submit(KBlockFile::TransferType type, std::uint64_t offset,
                              std::span<std::span<std::byte> const> buffers, void* context, Completion done);
        ktl::StatusCode SubmitFlush(void* context, Completion done);
        ktl::StatusCode Resize(std::uint64_t oldSize, std::uint64_t newSize, bool sparse);
        ktl::StatusCode GetEndOfFile(std::int64_t& size);
        ktl::StatusCode SetEndOfFile(std::int64_t size);
        ktl::StatusCode Trim(std::uint64_t start, std::uint64_t end);
        ktl::StatusCode QueryAllocations(std::uint64_t start, std::uint64_t length, std::vector<KBlockFile::AllocatedRange>& results);

    private:
        std::optional<opensf::os::async_file> Binding();
        std::mutex lock_;
        opensf::os::file file_;
        KxmFile kxm_;
        std::optional<AsyncFileBinding> async_;
    };
}
