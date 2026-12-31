#include "Common/ComponentImports.h"
#include <grp.h>
#include <pwd.h>
#include <unistd.h>

import std;
import boost.ut;
import opensf.common.strings;
import opensf.win32.errors;
import opensf.win32.security;

namespace
{
    using namespace boost::ut;
    using namespace Common;

    const suite<"PrincipalQueries"> tests = []
    {
        "PrincipalQueries/BufferedSidPreservesGroupIdentity"_test = []
        {
            SidSPtr original;
            expect(BufferedSid::CreateSPtr(WinBuiltinAdministratorsSid, original).IsSuccess()) << fatal;
            SidSPtr copy;
            expect(BufferedSid::CreateSPtr(original->PSid, copy).IsSuccess()) << fatal;
            expect(copy->PSid != original->PSid);
            original.reset();

            expect(copy->GetSubAuthorityCount() == 2);
            expect(copy->GetSubAuthority(0) == opensf::win32::GroupDomainId);
            expect(copy->GetSubAuthority(opensf::win32::UserIdIndex) == 0);
            std::wstring text;
            expect(copy->ToString(text).IsSuccess()) << fatal;
            expect(text == L"S-1-2-34-0");
        };

        "PrincipalQueries/PreserveOutputsAndMissingAccountErrors"_test = []
        {
            auto missing = L"os-miss-" + StringUtility::Utf8ToUtf16(std::to_string(::getpid()));
            std::vector<std::wstring> names{L"existing"};
            std::wstring comment = L"unchanged";
            expect(SecurityPrincipalHelper::GetMembers(missing, names).IsError(ErrorCodeValue::NotFound));
            expect(SecurityPrincipalHelper::GetMembership(missing, names).IsErrno(opensf::win32::InvalidParameter));
            expect(SecurityPrincipalHelper::GetUserComment(missing, comment).IsError(ErrorCodeValue::NotFound));
            expect(SecurityPrincipalHelper::GetGroupComment(missing, comment).IsError(ErrorCodeValue::NotFound));
            expect(names.size() == 1 && names.front() == L"existing");
            expect(comment == L"unchanged");
        };

        "PrincipalQueries/ExistingGroupWithoutMetadataIsNotMissing"_test = []
        {
            std::vector<char> storage(16384);
            group record{}, *info = nullptr;
            expect(::getgrgid_r(::getegid(), &record, storage.data(), storage.size(), &info) == 0 && info) << fatal;
            std::string name = info->gr_name;
            auto shadow = ("WF-Int-" + name).substr(0, 32);
            passwd entry{}, *metadata = nullptr;
            expect(::getpwnam_r(shadow.c_str(), &entry, storage.data(), storage.size(), &metadata) == 0) << fatal;
            std::wstring comment = L"unchanged";
            auto error = SecurityPrincipalHelper::GetGroupComment(StringUtility::Utf8ToUtf16(name), comment);
            if (metadata)
            {
                expect(error.IsSuccess());
                expect(comment == StringUtility::Utf8ToUtf16(metadata->pw_gecos ? metadata->pw_gecos : ""));
            }
            else
            {
                expect(error.IsError(ErrorCodeValue::InvalidState));
                expect(comment == L"unchanged");
            }
        };

        "PrincipalQueries/PrimaryGroupAndExplicitMembershipAreDistinct"_test = []
        {
            std::vector<char> storage(16384);
            passwd entry{}, *user = nullptr;
            expect(::getpwuid_r(::geteuid(), &entry, storage.data(), storage.size(), &user) == 0 && user) << fatal;
            auto account = StringUtility::Utf8ToUtf16(user->pw_name);
            auto primary = user->pw_gid;
            std::wstring comment;
            expect(SecurityPrincipalHelper::GetUserComment(account, comment).IsSuccess()) << fatal;
            expect(comment == StringUtility::Utf8ToUtf16(user->pw_gecos ? user->pw_gecos : ""));

            std::vector<std::wstring> groups{L"existing"};
            expect(SecurityPrincipalHelper::GetMembership(account, groups).IsSuccess()) << fatal;
            expect(groups.front() == L"existing");
            int count = 0;
            ::getgrouplist(user->pw_name, primary, nullptr, &count);
            expect(groups.size() == static_cast<size_t>(count) + 1);
            bool foundPrimary = false;
            for (size_t i = 1; i < groups.size(); ++i)
            {
                auto name = StringUtility::Utf16ToUtf8(groups[i]);
                group record{}, *info = nullptr;
                expect(::getgrnam_r(name.c_str(), &record, storage.data(), storage.size(), &info) == 0 && info) << fatal;
                foundPrimary |= info->gr_gid == primary;
                std::vector<std::wstring> expected{L"existing"}, members{L"existing"};
                for (auto p = info->gr_mem; p && *p; ++p)
                    expected.push_back(StringUtility::Utf8ToUtf16(*p));
                expect(SecurityPrincipalHelper::GetMembers(groups[i], members).IsSuccess()) << fatal;
                expect(std::ranges::equal(members, expected));
            }
            expect(foundPrimary);
        };
    };
}
