#include "Common/LinuxAccounts.h"

import std;
import boost.ut;

namespace
{
    using namespace boost::ut;
    using namespace Common;
    using Args = LinuxAccounts::Arguments;

    struct Commands
    {
        std::vector<Args> calls;
        std::vector<std::string> input;
        std::vector<int> statuses;
        LinuxAccounts accounts{[this](Args const & args, std::string_view data) {
            calls.push_back(args);
            input.emplace_back(data);
            return calls.size() <= statuses.size() ? statuses[calls.size() - 1] : 0;
        }};
    };

    const suite<"LinuxAccounts"> tests = []
    {
        "LinuxAccounts/PasswordOnlyGoesToStdin"_test = []
        {
            Commands fixture;
            auto & accounts = fixture.accounts;
            expect(accounts.CreateUser("app", L"one\ntwo", "comment").IsError(ErrorCodeValue::InvalidArgument));
            expect(accounts.CreateUser("bad:name", L"input", "").IsError(ErrorCodeValue::InvalidArgument));
            expect(fixture.calls.empty());
            expect(accounts.CreateUser("app", L"input", "it's $literal; text").IsSuccess()) << fatal;
            expect(fixture.calls.size() == 2) << fatal;
            expect(std::ranges::equal(fixture.calls[0], Args{"/usr/sbin/useradd", "-s", "/usr/sbin/nologin",
                "-r", "-N", "-M", "-c", "it's $literal; text", "-G", "ServiceFabricAllowedUsers", "--", "app"}));
            expect(std::ranges::equal(fixture.calls[1], Args{"/usr/sbin/chpasswd"}));
            expect(fixture.input[0].empty() && fixture.input[1] == "app:input\n");
        };

        "LinuxAccounts/RollBackOnlyNewUsers"_test = []
        {
            Commands existing;
            existing.statuses = {9};
            expect(existing.accounts.CreateUser("app", L"input", "").IsError(ErrorCodeValue::AlreadyExists));
            expect(existing.calls.size() == 1);
            Commands failed;
            failed.statuses = {0, 137};
            expect(failed.accounts.CreateUser("app", L"input", "").IsError(ErrorCodeValue::OperationFailed));
            expect(failed.calls.size() == 3) << fatal;
            expect(std::ranges::equal(failed.calls.back(), Args{"/usr/sbin/userdel", "--", "app"}));
        };

        "LinuxAccounts/GroupMetadataHasItsOwnLifecycle"_test = []
        {
            Commands fixture;
            fixture.statuses = {0, 9, 0, 0, 6};
            std::string name(32, 'g');
            auto shadow = "WF-Int-" + std::string(25, 'g');
            expect(fixture.accounts.CreateGroup(name, "metadata").IsSuccess()) << fatal;
            expect(fixture.accounts.DeleteGroup(name).IsSuccess()) << fatal;
            expect(fixture.calls.size() == 5) << fatal;
            expect(fixture.calls[1].back() == "WF-Int-MetaGroup");
            expect(fixture.calls[2].back() == shadow);
            expect(std::ranges::equal(fixture.calls[4], Args{"/usr/sbin/userdel", "--", shadow}));

            Commands collision;
            collision.statuses = {0, 9, 9};
            expect(collision.accounts.CreateGroup(name, "").IsError(ErrorCodeValue::AlreadyExists));
            expect(collision.calls.size() == 4) << fatal;
            expect(std::ranges::equal(collision.calls.back(), Args{"/usr/sbin/groupdel", "--", name}));
        };

        "LinuxAccounts/PrimaryGroupsAndProfileRemoval"_test = []
        {
            Commands fixture;
            auto & accounts = fixture.accounts;
            expect(accounts.AddMember("app", "sfuser", true).IsSuccess());
            expect(accounts.AddMember("app", "P_FSSUserffffffff", true).IsSuccess());
            expect(fixture.calls.size() == 2);
            expect(accounts.AddMember("FSSGroupffffffff", "P_FSSUserffffffff").IsSuccess());
            expect(fixture.calls.size() == 4) << fatal;
            expect(std::ranges::equal(fixture.calls.back(),
                Args{"/usr/sbin/usermod", "-g", "FSSGroupffffffff", "--", "P_FSSUserffffffff"}));
            expect(accounts.DeleteProfile("app", false).IsSuccess());
            expect(std::ranges::equal(fixture.calls.back(), Args{"/usr/sbin/userdel", "--remove", "--", "app"}));
            Commands failed;
            failed.statuses = {137, 6};
            expect(failed.accounts.DeleteProfile("app", true).IsSuccess());
            expect(failed.calls.size() == 2) << fatal;
            expect(std::ranges::equal(failed.calls.back(), Args{"/usr/sbin/userdel", "--", "app"}));
        };
    };
}
