#include "KtlFile.h"
#include <fcntl.h>
#include <sys/stat.h>

namespace fs = std::filesystem;

namespace
{
    using Names = KVolumeNamespace::NameArray;
    using Completion = KVolumeNamespace::Completion;

    NTSTATUS list(const fs::path& path, fs::file_type type, Names& names, KAllocator& allocator)
    {
        std::error_code error;
        fs::directory_iterator entry(path, error);
        if (error) { return LinuxError::LinuxErrorToNTStatus(error.value()); }
        names.Clear();
        for (; entry != fs::directory_iterator{}; entry.increment(error))
        {
            if (error) { break; }
            auto status = entry->symlink_status(error);
            if (error == std::errc::no_such_file_or_directory) { continue; }
            if (error) { break; }
            if (status.type() != type) { continue; }

            KWString name(allocator);
            name = Utf8To16(entry->path().filename().native());
            if (!NT_SUCCESS(name.Status())) { return name.Status(); }
            auto result = names.Append(std::move(name));
            if (!NT_SUCCESS(result)) { return result; }
        }
        return error ? LinuxError::LinuxErrorToNTStatus(error.value()) : STATUS_SUCCESS;
    }

    NTSTATUS attributes(const fs::path& path, FILE_NETWORK_OPEN_INFORMATION& result)
    {
        struct stat info;
        if (stat(path.c_str(), &info) != 0) { return LinuxError::LinuxErrorToNTStatus(errno); }
        auto nanoseconds = [](timespec time) { return time.tv_sec * 1'000'000'000LL + time.tv_nsec; };
        result.CreationTime.QuadPart = 0;
        result.LastAccessTime.QuadPart = nanoseconds(info.st_atim);
        result.LastWriteTime.QuadPart = nanoseconds(info.st_mtim);
        result.ChangeTime.QuadPart = nanoseconds(info.st_ctim);
        result.AllocationSize.QuadPart = info.st_blocks * 512;
        result.EndOfFile.QuadPart = info.st_size;
        result.FileAttributes = S_ISDIR(info.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
        return STATUS_SUCCESS;
    }

    enum class Action { CreateDirectory, Remove, Files, Directories, Attributes, Rename };

    class FileOperation final : public KAsyncContextBase, public KThreadPool::WorkItem
    {
        K_FORCE_SHARED(FileOperation);

        fs::path path_;
        fs::path destination_;
        Action action_;
        Names* names_ = nullptr;
        FILE_NETWORK_OPEN_INFORMATION* attributes_ = nullptr;
        bool overwrite_ = false;

        FileOperation(std::wstring_view path, Action action, Names* names = nullptr)
            : action_(action), names_(names)
        {
            SetConstructorStatus(ktl::file::native_path(path, path_));
        }

        FileOperation(std::wstring_view path, FILE_NETWORK_OPEN_INFORMATION& result)
            : FileOperation(path, Action::Attributes)
        {
            attributes_ = &result;
        }

        FileOperation(std::wstring_view from, std::wstring_view to, bool overwrite)
            : FileOperation(from, Action::Rename)
        {
            if (NT_SUCCESS(Status())) { SetConstructorStatus(ktl::file::native_path(to, destination_)); }
            overwrite_ = overwrite;
        }

        void OnStart() override
        {
            GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);
        }

        NTSTATUS run()
        {
            std::error_code error;
            switch (action_)
            {
            case Action::CreateDirectory:
                // Preserve 0775 before umask, without a create-then-chmod race.
                if (mkdir(path_.c_str(), 0775) != 0) { return LinuxError::LinuxErrorToNTStatus(errno); }
                return STATUS_SUCCESS;
            case Action::Remove:
                if (fs::remove(path_, error)) { return STATUS_SUCCESS; }
                return error ? LinuxError::LinuxErrorToNTStatus(error.value()) : STATUS_OBJECT_NAME_NOT_FOUND;
            case Action::Files:
                return list(path_, fs::file_type::regular, *names_, GetThisAllocator());
            case Action::Directories:
                return list(path_, fs::file_type::directory, *names_, GetThisAllocator());
            case Action::Attributes:
                return attributes(path_, *attributes_);
            case Action::Rename:
                if (renameat2(AT_FDCWD, path_.c_str(), AT_FDCWD, destination_.c_str(),
                              overwrite_ ? 0 : RENAME_NOREPLACE) != 0)
                {
                    return LinuxError::LinuxErrorToNTStatus(errno);
                }
                return STATUS_SUCCESS;
            }
            return STATUS_INVALID_PARAMETER;
        }

        void Execute() override
        {
            NTSTATUS status;
            try { status = run(); }
            catch (const std::bad_alloc&) { status = STATUS_INSUFFICIENT_RESOURCES; }
            catch (const std::range_error&) { status = STATUS_OBJECT_NAME_INVALID; }
            Complete(status);
        }

    public:
        template<class... Args>
        static SPtr make(KAllocator& allocator, Args&&... args)
        {
            return _new(KTL_TAG_NAMESPACE, allocator) FileOperation(std::forward<Args>(args)...);
        }

        static NTSTATUS start(SPtr op, Completion completion, KAsyncContextBase* parent)
        {
            if (!op) { return STATUS_INSUFFICIENT_RESOURCES; }
            if (!NT_SUCCESS(op->Status())) { return op->Status(); }
            op->Start(parent, completion);
            return STATUS_PENDING;
        }

        static ktl::Awaitable<NTSTATUS> await(SPtr op, KAsyncContextBase* parent)
        {
            if (!op) { co_return STATUS_INSUFFICIENT_RESOURCES; }
            if (!NT_SUCCESS(op->Status())) { co_return op->Status(); }
            ktl::kasync::InplaceStartAwaiter awaiter(*op, parent, nullptr);
            co_return co_await awaiter;
        }
    };

    FileOperation::~FileOperation() = default;
}

NTSTATUS KVolumeNamespace::CreateFullyQualifiedName(
    std::wstring_view directory, std::wstring_view name, KWString& result)
{
    try
    {
        std::wstring path(directory);
        if (!path.ends_with(L'/')) { path += L'/'; }
        path += name;
        result = std::wstring_view(path);
        return result.Status();
    }
    catch (const std::bad_alloc&) { return STATUS_INSUFFICIENT_RESOURCES; }
}

NTSTATUS KVolumeNamespace::SplitAndNormalizeObjectPath(
    std::wstring_view path, KWString& root, KWString& relativePath)
{
    auto separator = path.find(L'/');
    if (separator == path.npos)
    {
        root.Reset();
        relativePath.Reset();
        return STATUS_INVALID_PARAMETER;
    }
    if (separator == 0)
    {
        relativePath = path;
        root.Reset();
        return relativePath.Status();
    }
    KWString prefix(root.GetAllocator());
    auto status = CreateFullyQualifiedName(L"/", path.substr(0, separator), prefix);
    if (!NT_SUCCESS(status)) { return status; }
    relativePath = path.substr(separator);
    root = std::move(prefix);
    return relativePath.Status();
}

NTSTATUS KVolumeNamespace::SplitObjectPathInPathAndFilename(
    KAllocator&, std::wstring_view path, KWString& directory, KWString& filename)
{
    auto separator = path.rfind(L'/');
    if (separator == path.npos)
    {
        directory.Reset();
        filename.Reset();
        return STATUS_INVALID_PARAMETER;
    }
    // Either output may own the input view.
    KWString parent(directory.GetAllocator());
    parent = path.substr(0, separator + 1);
    if (!NT_SUCCESS(parent.Status())) { return parent.Status(); }
    filename = path.substr(separator + 1);
    directory = std::move(parent);
    return filename.Status();
}

NTSTATUS KVolumeNamespace::CreateDirectory(std::wstring_view path, KAllocator& allocator,
    Completion completion, KAsyncContextBase* parent)
{
    return FileOperation::start(FileOperation::make(allocator, path, Action::CreateDirectory), completion, parent);
}

ktl::Awaitable<NTSTATUS> KVolumeNamespace::CreateDirectoryAsync(
    std::wstring_view path, KAllocator& allocator, KAsyncContextBase* parent)
{
    return FileOperation::await(FileOperation::make(allocator, path, Action::CreateDirectory), parent);
}

NTSTATUS KVolumeNamespace::DeleteFileOrDirectory(std::wstring_view path, KAllocator& allocator,
    Completion completion, KAsyncContextBase* parent)
{
    return FileOperation::start(FileOperation::make(allocator, path, Action::Remove), completion, parent);
}

ktl::Awaitable<NTSTATUS> KVolumeNamespace::DeleteFileOrDirectoryAsync(
    std::wstring_view path, KAllocator& allocator, KAsyncContextBase* parent)
{
    return FileOperation::await(FileOperation::make(allocator, path, Action::Remove), parent);
}

NTSTATUS KVolumeNamespace::QueryDirectories(std::wstring_view path, NameArray& names,
    KAllocator& allocator, Completion completion, KAsyncContextBase* parent)
{
    return FileOperation::start(FileOperation::make(allocator, path, Action::Directories, &names), completion, parent);
}

ktl::Awaitable<NTSTATUS> KVolumeNamespace::QueryDirectoriesAsync(
    std::wstring_view path, NameArray& names, KAllocator& allocator, KAsyncContextBase* parent)
{
    return FileOperation::await(FileOperation::make(allocator, path, Action::Directories, &names), parent);
}

NTSTATUS KVolumeNamespace::QueryFiles(std::wstring_view path, NameArray& names,
    KAllocator& allocator, Completion completion, KAsyncContextBase* parent)
{
    return FileOperation::start(FileOperation::make(allocator, path, Action::Files, &names), completion, parent);
}

ktl::Awaitable<NTSTATUS> KVolumeNamespace::QueryFilesAsync(
    std::wstring_view path, NameArray& names, KAllocator& allocator, KAsyncContextBase* parent)
{
    return FileOperation::await(FileOperation::make(allocator, path, Action::Files, &names), parent);
}

NTSTATUS KVolumeNamespace::QueryFullFileAttributes(std::wstring_view path, KAllocator& allocator,
    FILE_NETWORK_OPEN_INFORMATION& result, Completion completion, KAsyncContextBase* parent)
{
    return FileOperation::start(FileOperation::make(allocator, path, result), completion, parent);
}

ktl::Awaitable<NTSTATUS> KVolumeNamespace::QueryFullFileAttributesAsync(std::wstring_view path,
    KAllocator& allocator, FILE_NETWORK_OPEN_INFORMATION& result, KAsyncContextBase* parent)
{
    return FileOperation::await(FileOperation::make(allocator, path, result), parent);
}

NTSTATUS KVolumeNamespace::RenameFile(std::wstring_view from, std::wstring_view to, bool overwrite,
    KAllocator& allocator, Completion completion, KAsyncContextBase* parent)
{
    return FileOperation::start(FileOperation::make(allocator, from, to, overwrite), completion, parent);
}

ktl::Awaitable<NTSTATUS> KVolumeNamespace::RenameFileAsync(std::wstring_view from, std::wstring_view to,
    bool overwrite, KAllocator& allocator, KAsyncContextBase* parent)
{
    return FileOperation::await(FileOperation::make(allocator, from, to, overwrite), parent);
}
