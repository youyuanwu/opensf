#include <cerrno>
#include <cstdlib>
#include <windows.h>
#include "Common/ErrorCode.h"
#include "Common/FabricSerialization.h"
#include "Hosting2/CreateSymbolicLinkRequest.h"

import boost.ut;
import opensf.common.strings;

namespace
{
    using namespace boost::ut;
    namespace fs = std::filesystem;

    const suite<"HostingSymbolicLinks"> tests = []
    {
        "HostingSymbolicLinks/PreserveExistingLinksAndRollbackBatch"_test = []
        {
            char directory[] = "hosting-links-XXXXXX";
            expect(::mkdtemp(directory) != nullptr) << fatal;
            fs::path root(directory);
            KFinally([&] { fs::remove_all(root); });
            fs::create_directory(root / "target");
            fs::create_directory_symlink("target", root / "existing");
            auto prefix = Common::StringUtility::Utf8ToUtf16(directory) + L"\\";
            std::vector<ArrayPair<std::wstring, std::wstring>> links(2);
            links[0].key = prefix + L"existing";
            links[0].value = L"other";
            links[1].key = prefix + L"link \u4e2d";
            links[1].value = L".\\target";
            auto link = root / "link \xe4\xb8\xad";
            auto apply = [&] {
                return Hosting2::CreateSymbolicLinks(
                    Hosting2::CreateSymbolicLinkRequest(links, SYMBOLIC_LINK_FLAG_DIRECTORY), L"test");
            };
            expect(apply().IsSuccess()) << fatal;
            expect(fs::equivalent(link, root / "target"));
            expect(fs::read_symlink(root / "existing") == "target");
            fs::remove(link);

            links.emplace_back().key = prefix + L"target";
            links.back().value = L"other";
            expect(apply().IsErrno(EEXIST));
            expect(!fs::is_symlink(link));
            expect(fs::is_directory(root / "target"));
            expect(fs::read_symlink(root / "existing") == "target");
        };
    };
}
