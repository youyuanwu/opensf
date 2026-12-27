#pragma once

#include "Common/ErrorCode.h"
#include <expected>
#include <functional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace Common
{
    // Linux SF provisioning policy. The runner is the only mutating boundary.
    struct LinuxAccounts
    {
        using Arguments = std::vector<std::string>;
        using Result = std::expected<int, std::error_code>;
        std::function<Result(Arguments const &, std::string_view)> execute;

        ErrorCode CreateUser(std::string const & name, std::wstring const & password, std::string const & comment) const;
        ErrorCode CreateGroup(std::string const & name, std::string const & comment) const;
        ErrorCode DeleteUser(std::string const & name) const;
        ErrorCode DeleteProfile(std::string const & name, bool ignoreProfileError) const;
        ErrorCode DeleteGroup(std::string const & name) const;
        ErrorCode AddMember(std::string const & group, std::string const & user, bool replace = false) const;
        ErrorCode RemoveMember(std::string const & group, std::string const & user) const;
        ErrorCode UpdateComment(std::string const & name, std::string const & comment) const;
        static std::string ShadowUser(std::string const & group);

    private:
        enum class Operation { Create, Ensure, Modify, Delete };
        ErrorCode Run(Arguments const & args, Operation operation, std::string_view input = {}) const;
    };
}
