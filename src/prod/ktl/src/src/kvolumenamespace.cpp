#include "KtlFile.h"
#include <fcntl.h>
#include <sys/stat.h>

import std;
import opensf.os.error;

namespace fs = std::filesystem;

namespace
{
    using Names = KVolumeNamespace::NameArray;
    using Completion = KVolumeNamespace::Completion;
    using FileMetadata = KVolumeNamespace::FileMetadata;

    std::error_code attributes(const fs::path& path, FileMetadata& result)
    {
        struct stat info;
        if (stat(path.c_str(), &info) != 0) { return opensf::os::errno_code(); }
        auto timestamp = [](timespec time)
        {
            using namespace std::chrono;
            return FileMetadata::Timestamp{seconds{time.tv_sec}} + nanoseconds{time.tv_nsec};
        };
        result = {
            .lastAccess = timestamp(info.st_atim),
            .lastWrite = timestamp(info.st_mtim),
            .lastChange = timestamp(info.st_ctim),
            .allocatedBytes = static_cast<std::uint64_t>(info.st_blocks) * 512,
            .sizeBytes = static_cast<std::uint64_t>(info.st_size),
            .isDirectory = S_ISDIR(info.st_mode),
        };
        return {};
    }

    enum class Action { CreateDirectory, Remove, Files, Directories, Attributes, Rename };

    class FileOperation final : public KAsyncContextBase, public KThreadPool::WorkItem
    {
        K_FORCE_SHARED(FileOperation);

        fs::path path_;
        fs::path destination_;
        Action action_;
        Names* names_ = nullptr;
        FileMetadata* attributes_ = nullptr;
        bool overwrite_ = false;

        FileOperation(std::wstring_view path, Action action, Names* names = nullptr)
            : action_(action), names_(names)
        {
            SetConstructorStatus(ktl::file::path_status(path, path_));
        }

        FileOperation(std::wstring_view path, FileMetadata& result)
            : FileOperation(path, Action::Attributes)
        {
            attributes_ = &result;
        }

        FileOperation(std::wstring_view from, std::wstring_view to, bool overwrite)
            : FileOperation(from, Action::Rename)
        {
            if (ktl::status::succeeded(Status())) { SetConstructorStatus(ktl::file::path_status(to, destination_)); }
            overwrite_ = overwrite;
        }

        void OnStart() override
        {
            GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);
        }

        std::error_code run()
        {
            std::error_code error;
            switch (action_)
            {
            case Action::CreateDirectory:
                // Preserve 0775 before umask, without a create-then-chmod race.
                if (mkdir(path_.c_str(), 0775) != 0) { return opensf::os::errno_code(); }
                return {};
            case Action::Remove:
                if (fs::remove(path_, error)) { return {}; }
                return error ? error : std::make_error_code(std::errc::no_such_file_or_directory);
            case Action::Files:
                return ktl::file::list(path_, fs::file_type::regular, *names_);
            case Action::Directories:
                return ktl::file::list(path_, fs::file_type::directory, *names_);
            case Action::Attributes:
                return attributes(path_, *attributes_);
            case Action::Rename:
                if (renameat2(AT_FDCWD, path_.c_str(), AT_FDCWD, destination_.c_str(),
                              overwrite_ ? 0 : RENAME_NOREPLACE) != 0)
                {
                    return opensf::os::errno_code();
                }
                return {};
            }
            return std::make_error_code(std::errc::invalid_argument);
        }

        void Execute() override
        {
            ktl::StatusCode status = ktl::status::success;
            try
            {
                auto error = run();
                if (error == std::errc::illegal_byte_sequence) { status = ktl::status::object_name_invalid; }
                else if (error) { status = LinuxError::LinuxErrorToNTStatus(error.value()); }
            }
            catch (const std::bad_alloc&) { status = ktl::status::insufficient_resources; }
            Complete(status);
        }

    public:
        template<class... Args>
        static SPtr make(KAllocator& allocator, Args&&... args)
        {
            return _new(KTL_TAG_NAMESPACE, allocator) FileOperation(std::forward<Args>(args)...);
        }

        static ktl::StatusCode start(SPtr op, Completion completion, KAsyncContextBase* parent)
        {
            if (!op) { return ktl::status::insufficient_resources; }
            if (!ktl::status::succeeded(op->Status())) { return op->Status(); }
            op->Start(parent, completion);
            return ktl::status::pending;
        }

        static ktl::Awaitable<ktl::StatusCode> await(SPtr op, KAsyncContextBase* parent)
        {
            if (!op) { co_return ktl::status::insufficient_resources; }
            if (!ktl::status::succeeded(op->Status())) { co_return op->Status(); }
            ktl::kasync::InplaceStartAwaiter awaiter(*op, parent, nullptr);
            co_return co_await awaiter;
        }
    };

    FileOperation::~FileOperation() = default;
}

ktl::StatusCode KVolumeNamespace::CreateFullyQualifiedName(
    /* [in] */ std::wstring_view directory, /* [in] */ std::wstring_view name, /* [out] */ std::wstring& result)
{
    try
    {
        std::wstring path(directory);
        if (!path.ends_with(L'/')) { path += L'/'; }
        path += name;
        result = std::move(path);
        return ktl::status::success;
    }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
}

ktl::StatusCode KVolumeNamespace::SplitAndNormalizeObjectPath(
    /* [in] */ std::wstring_view path, /* [out] */ std::wstring& root, /* [out] */ std::wstring& relativePath)
try
{
    auto separator = path.find(L'/');
    if (separator == path.npos)
    {
        root.clear();
        relativePath.clear();
        return ktl::status::invalid_parameter;
    }
    std::wstring prefix;
    if (separator) { prefix.append(L"/").append(path.substr(0, separator)); }
    relativePath = path.substr(separator);
    root = std::move(prefix);
    return ktl::status::success;
}
catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }

ktl::StatusCode KVolumeNamespace::SplitObjectPathInPathAndFilename(
    /* [in] */ std::wstring_view path, /* [out] */ std::wstring& directory, /* [out] */ std::wstring& filename)
try
{
    auto separator = path.rfind(L'/');
    if (separator == path.npos)
    {
        directory.clear();
        filename.clear();
        return ktl::status::invalid_parameter;
    }
    // Either output may own the input view.
    std::wstring parent(path.substr(0, separator + 1));
    filename = path.substr(separator + 1);
    directory = std::move(parent);
    return ktl::status::success;
}
catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }

ktl::StatusCode KVolumeNamespace::CreateDirectoryW(/* [in] */ std::wstring_view path, /* [in] */ KAllocator& allocator,
    /* [in] */ Completion completion, /* [in][optional] */ KAsyncContextBase* parent)
{
    return FileOperation::start(FileOperation::make(allocator, path, Action::CreateDirectory), completion, parent);
}

ktl::Awaitable<ktl::StatusCode> KVolumeNamespace::CreateDirectoryAsync(
    /* [in] */ std::wstring_view path, /* [in] */ KAllocator& allocator, /* [in][optional] */ KAsyncContextBase* parent)
{
    return FileOperation::await(FileOperation::make(allocator, path, Action::CreateDirectory), parent);
}

ktl::StatusCode KVolumeNamespace::DeleteFileOrDirectory(/* [in] */ std::wstring_view path, /* [in] */ KAllocator& allocator,
    /* [in] */ Completion completion, /* [in][optional] */ KAsyncContextBase* parent)
{
    return FileOperation::start(FileOperation::make(allocator, path, Action::Remove), completion, parent);
}

ktl::Awaitable<ktl::StatusCode> KVolumeNamespace::DeleteFileOrDirectoryAsync(
    /* [in] */ std::wstring_view path, /* [in] */ KAllocator& allocator, /* [in][optional] */ KAsyncContextBase* parent)
{
    return FileOperation::await(FileOperation::make(allocator, path, Action::Remove), parent);
}

ktl::StatusCode KVolumeNamespace::QueryDirectories(/* [in] */ std::wstring_view path, /* [out] */ NameArray& names,
    /* [in] */ KAllocator& allocator, /* [in] */ Completion completion, /* [in][optional] */ KAsyncContextBase* parent)
{
    return FileOperation::start(FileOperation::make(allocator, path, Action::Directories, &names), completion, parent);
}

ktl::Awaitable<ktl::StatusCode> KVolumeNamespace::QueryDirectoriesAsync(
    /* [in] */ std::wstring_view path, /* [out] */ NameArray& names, /* [in] */ KAllocator& allocator, /* [in][optional] */ KAsyncContextBase* parent)
{
    return FileOperation::await(FileOperation::make(allocator, path, Action::Directories, &names), parent);
}

ktl::StatusCode KVolumeNamespace::QueryFiles(/* [in] */ std::wstring_view path, /* [out] */ NameArray& names,
    /* [in] */ KAllocator& allocator, /* [in] */ Completion completion, /* [in][optional] */ KAsyncContextBase* parent)
{
    return FileOperation::start(FileOperation::make(allocator, path, Action::Files, &names), completion, parent);
}

ktl::Awaitable<ktl::StatusCode> KVolumeNamespace::QueryFilesAsync(
    /* [in] */ std::wstring_view path, /* [out] */ NameArray& names, /* [in] */ KAllocator& allocator, /* [in][optional] */ KAsyncContextBase* parent)
{
    return FileOperation::await(FileOperation::make(allocator, path, Action::Files, &names), parent);
}

ktl::StatusCode KVolumeNamespace::QueryFullFileAttributes(/* [in] */ std::wstring_view path, /* [in] */ KAllocator& allocator,
    /* [out] */ FileMetadata& result, /* [in] */ Completion completion, /* [in][optional] */ KAsyncContextBase* parent)
{
    return FileOperation::start(FileOperation::make(allocator, path, result), completion, parent);
}

ktl::Awaitable<ktl::StatusCode> KVolumeNamespace::QueryFullFileAttributesAsync(/* [in] */ std::wstring_view path,
    /* [in] */ KAllocator& allocator, /* [out] */ FileMetadata& result, /* [in][optional] */ KAsyncContextBase* parent)
{
    return FileOperation::await(FileOperation::make(allocator, path, result), parent);
}

ktl::StatusCode KVolumeNamespace::RenameFile(/* [in] */ std::wstring_view from, /* [in] */ std::wstring_view to, /* [in] */ bool overwrite,
    /* [in] */ KAllocator& allocator, /* [in] */ Completion completion, /* [in][optional] */ KAsyncContextBase* parent)
{
    return FileOperation::start(FileOperation::make(allocator, from, to, overwrite), completion, parent);
}

ktl::Awaitable<ktl::StatusCode> KVolumeNamespace::RenameFileAsync(/* [in] */ std::wstring_view from, /* [in] */ std::wstring_view to,
    /* [in] */ bool overwrite, /* [in] */ KAllocator& allocator, /* [in][optional] */ KAsyncContextBase* parent)
{
    return FileOperation::await(FileOperation::make(allocator, from, to, overwrite), parent);
}
