#pragma once

#include <mutex>
#include <optional>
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
                      KBlockFile::CreateOptions options, bool sparse, bool writeThrough, std::uint64_t& size);
        void Close();
        bool IsOpen();
        void* QueryFileHandle(std::uint32_t workers);
        static constexpr std::uint32_t MaxIoSize = 1024 * 1024;
        static constexpr auto MaxBuffers = MaxIoSize / KBlockFile::BlockSize;

        ktl::StatusCode Submit(KBlockFile::TransferType type, std::uint64_t offset,
            opensf::os::async_file::mutable_buffers buffers, std::invocable<ktl::StatusCode> auto done)
        {
            return WithFile([&](opensf::os::async_file& file) {
                if (buffers.empty() || buffers.size() > MaxBuffers) { return status::invalid_parameter; }
                auto complete = [done](std::error_code error, std::size_t bytes) {
                    // KTL treats EOF before any data as a failed transfer.
                    done(!error && !bytes ? status::internal_error : ToStatus(error));
                };
                if (type == KBlockFile::eWrite) { file.async_write_at(offset, buffers, complete); }
                else { file.async_read_at(offset, buffers, complete); }
                return status::pending;
            });
        }

        ktl::StatusCode SubmitFlush(std::invocable<ktl::StatusCode> auto done)
        {
            return WithFile([&](opensf::os::async_file& file) {
                file.async_flush([done](std::error_code error, std::size_t) { done(ToStatus(error)); });
                return status::pending;
            });
        }

        ktl::StatusCode Resize(std::uint64_t oldSize, std::uint64_t newSize, bool sparse, KAllocator& allocator);
        ktl::StatusCode GetEndOfFile(std::int64_t& size);
        ktl::StatusCode SetEndOfFile(std::int64_t size);
        ktl::StatusCode Trim(std::uint64_t start, std::uint64_t end);
        ktl::StatusCode QueryAllocations(std::uint64_t start, std::uint64_t length, std::vector<KBlockFile::AllocatedRange>& results);

    private:
        ktl::StatusCode WithFile(auto submit)
        try
        {
            auto file = Binding();
            if (!file) { return status::invalid_handle; }
            return submit(*file);
        }
        catch (const std::bad_alloc&) { return status::insufficient_resources; }
        catch (const std::system_error& error) { return ToStatus(error.code()); }

        static ktl::StatusCode ToStatus(std::error_code error);
        std::optional<opensf::os::async_file> Binding();
        std::mutex lock_;
        opensf::os::file file_;
        KxmFile kxm_;
        std::optional<AsyncFileBinding> async_;
    };
}
