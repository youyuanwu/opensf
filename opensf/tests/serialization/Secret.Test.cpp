#include <ostream>
#include <string>

import boost.ut;
import opensf.servicemodel.management;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    boost::ut::suite<"SecretModel"> const tests = []
    {
        using namespace boost::ut;
        using namespace Management::CentralSecretService;

        "SecretModel/NamesUseNonEmptyAsciiIdentifiers"_test = []
        {
            expect(Secret::ValidateCharacters(L"worker-AZ_09"));
            expect(!Secret::ValidateCharacters(L""));
            expect(!Secret::ValidateCharacters(L"worker.name"));
            expect(!Secret::ValidateCharacters(L"worker/name"));
            expect(!Secret::ValidateCharacters(L"worker\u00e9"));
            expect(!Secret::ValidateCharacters(std::wstring(L"name\0extra", 10)));
        };

        "SecretModel/MetadataKeepsNameAndVersion"_test = []
        {
            Secret input(L"worker", L"v2", L"", L"", L"", L"");
            SecretResourceMetadata metadata(input);
            expect(metadata.get_SecretName() == L"worker");
            expect(metadata.get_SecretVersion() == L"v2");
        };
    };
}
