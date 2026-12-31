#include "Common/LinuxAccounts.h"
#include <string.h>

import std;
import opensf.common.strings;
import opensf.os.identity;
import opensf.os.process;

using namespace Common;

namespace
{
    bool ValidName(std::string const & name)
    {
        return !name.empty() && name.front() != '-' && !name.contains('\0') &&
            name.find_first_of(":,\r\n/") == std::string::npos;
    }

    bool FileStoreUser(std::string const & name)
    {
        return name == "P_FSSUserffffffff" || name == "S_FSSUserffffffff";
    }

    struct PasswordInput
    {
        std::string data;
        ~PasswordInput() { ::explicit_bzero(data.data(), data.size()); }
    };
}

std::string LinuxAccounts::ShadowUser(std::string const & group)
{
    return ("WF-Int-" + group).substr(0, 32);
}

ErrorCode LinuxAccounts::Run(Arguments const & args, Operation operation, std::string_view input) const
{
    for (int attempt = 0; attempt <= 5; ++attempt)
    {
        if (attempt) std::this_thread::sleep_for(std::chrono::milliseconds(100));
        auto result = execute(args, input);
        if (!result) return ErrorCode::FromErrno(result.error().value());
        int code = *result;
        if (code == 0) return ErrorCodeValue::Success;
        if (code > 128) break;
        // Never set a password on an existing account, even if creation raced.
        if (code == 9 && operation == Operation::Create) return ErrorCodeValue::AlreadyExists;
        if (code == 9 && operation == Operation::Ensure) return ErrorCodeValue::Success;
        if (operation == Operation::Delete && (code == 3 || code == 6 || code == 7 || code == 8))
            return ErrorCodeValue::Success;
        if (code == 6 && operation == Operation::Modify) return ErrorCodeValue::NotFound;
    }
    return ErrorCodeValue::OperationFailed;
}

ErrorCode LinuxAccounts::CreateUser(std::string const & name, std::wstring const & password, std::string const & comment) const
{
    if (!ValidName(name) || password.contains(L'\0') || password.find_first_of(L"\r\n") != std::wstring::npos)
        return ErrorCodeValue::InvalidArgument;

    PasswordInput secret{StringUtility::Utf16ToUtf8(password)};
    if (name.size() + secret.data.size() + 2 > opensf::os::max_process_input)
        return ErrorCodeValue::InvalidArgument;
    PasswordInput line;
    line.data.reserve(name.size() + secret.data.size() + 2);
    line.data.append(name).append(":").append(secret.data).append("\n");

    bool fileStore = FileStoreUser(name);
    auto error = Run({"/usr/sbin/useradd", "-s", fileStore ? "/usr/bin/rssh" : "/usr/sbin/nologin",
        "-r", "-N", "-M", "-c", comment, "-G", "ServiceFabricAllowedUsers", "--", name}, Operation::Create);
    if (!error.IsSuccess()) return error;

    error = Run({"/usr/sbin/chpasswd"}, Operation::Modify, line.data);
    if (error.IsSuccess() && fileStore)
    {
        auto group = opensf::os::group_members("rsshusers");
        if (group)
            error = Run({"/usr/sbin/usermod", "-a", "-G", "rsshusers", "--", name}, Operation::Modify);
        else if (group.error() != std::errc::no_such_file_or_directory)
            error = ErrorCode::FromErrno(group.error().value());
    }
    if (!error.IsSuccess()) DeleteUser(name).ReadValue();
    return error;
}

ErrorCode LinuxAccounts::CreateGroup(std::string const & name, std::string const & comment) const
{
    if (!ValidName(name)) return ErrorCodeValue::InvalidArgument;
    auto error = Run({"/usr/sbin/groupadd", "-r", "--", name}, Operation::Create);
    if (!error.IsSuccess()) return error;

    // Linux has no group comment field. SF stores it on a dedicated shadow user.
    std::string const metadata = "WF-Int-MetaGroup";
    error = Run({"/usr/sbin/groupadd", "-r", "--", metadata}, Operation::Ensure);
    if (error.IsSuccess())
        error = Run({"/usr/sbin/useradd", "-s", "/usr/sbin/nologin", "-r", "-c", comment,
            "-g", metadata, "--", ShadowUser(name)}, Operation::Create);
    if (!error.IsSuccess())
        Run({"/usr/sbin/groupdel", "--", name}, Operation::Delete).ReadValue();
    return error;
}

ErrorCode LinuxAccounts::DeleteUser(std::string const & name) const
{
    if (!ValidName(name)) return ErrorCodeValue::InvalidArgument;
    return Run({"/usr/sbin/userdel", "--", name}, Operation::Delete);
}

ErrorCode LinuxAccounts::DeleteProfile(std::string const & name, bool ignoreProfileError) const
{
    if (!ValidName(name)) return ErrorCodeValue::InvalidArgument;
    auto error = Run({"/usr/sbin/userdel", "--remove", "--", name}, Operation::Delete);
    if (!error.IsSuccess() && ignoreProfileError) return DeleteUser(name);
    return error;
}

ErrorCode LinuxAccounts::DeleteGroup(std::string const & name) const
{
    if (!ValidName(name)) return ErrorCodeValue::InvalidArgument;
    auto error = Run({"/usr/sbin/groupdel", "--", name}, Operation::Delete);
    if (!error.IsSuccess()) return error;
    return DeleteUser(ShadowUser(name));
}

ErrorCode LinuxAccounts::UpdateComment(std::string const & name, std::string const & comment) const
{
    if (!ValidName(name)) return ErrorCodeValue::InvalidArgument;
    return Run({"/usr/sbin/usermod", "-c", comment, "--", name}, Operation::Modify);
}

ErrorCode LinuxAccounts::AddMember(std::string const & group, std::string const & user, bool replace) const
{
    if (!ValidName(group) || !ValidName(user)) return ErrorCodeValue::InvalidArgument;
    if (!replace && (group == "ServiceFabricAllowedUsers" || group == "ServiceFabricAdministrators"))
    {
        auto error = Run({"/usr/sbin/groupadd", "-r", "--", group}, Operation::Ensure);
        if (!error.IsSuccess()) return error;
    }
    auto error = Run({"/usr/sbin/usermod", "-a", "-G", group, "--", user}, Operation::Modify);
    if (!error.IsSuccess()) return error;

    bool setPrimary = FileStoreUser(user) ? group == "FSSGroupffffffff" : replace && user != "sfuser";
    if (setPrimary) return Run({"/usr/sbin/usermod", "-g", group, "--", user}, Operation::Modify);
    return ErrorCodeValue::Success;
}

ErrorCode LinuxAccounts::RemoveMember(std::string const & group, std::string const & user) const
{
    if (!ValidName(group) || !ValidName(user)) return ErrorCodeValue::InvalidArgument;
    return Run({"/usr/bin/gpasswd", "-d", user, "--", group}, Operation::Delete);
}
