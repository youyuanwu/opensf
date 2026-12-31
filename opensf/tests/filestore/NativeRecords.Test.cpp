#include "Management/FileStoreService/FileRecordTypes.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "client/ClientServerTransport/ListRequest.h"

import std;
import boost.ut;

namespace
{
    using namespace boost::ut;
    using namespace Management::FileStoreService;

    struct LegacyListRequest : Serialization::FabricSerializable
    {
        std::wstring path;
        unsigned char details = 0;
        unsigned char recursive = 0;
        std::wstring token;
        bool paging = false;
        FABRIC_FIELDS_05(path, details, recursive, token, paging);
    };

    const suite<"NativeFileStore"> tests = []
    {
        "NativeFileStore/ListFlagsKeepByteWireFormat"_test = []
        {
            ListRequest request(L"root", true, false, L"next", true);
            Common::ByteBuffer bytes;
            expect(Common::FabricSerializer::Serialize(&request, bytes).IsSuccess()) << fatal;
            LegacyListRequest legacy;
            expect(Common::FabricSerializer::Deserialize(legacy, bytes).IsSuccess()) << fatal;
            expect(legacy.details == 1 && legacy.recursive == 0 && legacy.paging);
            expect(legacy.path == L"root" && legacy.token == L"next");

            legacy.details = 0;
            legacy.recursive = 2;
            bytes.clear();
            expect(Common::FabricSerializer::Serialize(&legacy, bytes).IsSuccess()) << fatal;
            ListRequest restored;
            expect(Common::FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            expect(!restored.ShouldIncludeDetails && restored.IsRecursive && restored.IsPaging);
        };

        "NativeFileStore/MetadataPreservesFullVersionAndUploadIdentity"_test = []
        {
            auto id = Common::Guid::NewGuid();
            StoreFileVersion version(0x100000001LL, 0x200000002LL, 0x300000003ULL);
            FileMetadata metadata(L"App/Package", version, FileState::Committed, id);
            Common::ByteBuffer bytes;
            expect(Common::FabricSerializer::Serialize(&metadata, bytes).IsSuccess()) << fatal;
            FileMetadata restored;
            expect(Common::FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            expect(restored.StoreRelativeLocation == L"App/Package");
            expect(restored.CurrentVersion == version);
            expect(restored.State == FileState::Committed);
            expect(restored.UploadRequestId == id);
        };
    };
}
