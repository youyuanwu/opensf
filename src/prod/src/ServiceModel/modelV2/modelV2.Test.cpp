//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

#include "Common/Directory.h"
#include <cstdint>
#include "Common/Environment.h"
#include "Common/FabricSerializer.h"
#include "Common/File.h"
#include "Common/Path.h"
#include "ServiceModel/modelV2/ModelV2Types.h"

import std;
import boost.ut;
import opensf.common.formatting;

using boost::ut::expect;
using boost::ut::fatal;

namespace ServiceModelTests
{
    using namespace Common;
    using namespace ServiceModel::ModelV2;
    using namespace ServiceModel;

    StringLiteral const TestSource("ModelV2Test");
    std::wstring const TestFilesDirectory(L"modelV2TestFiles");
    std::wstring const ValidFileSuffix(L"_valid");

    class Application
        : public Common::IFabricJsonSerializable
        , public Serialization::FabricSerializable
    {
    public:
        BEGIN_JSON_SERIALIZABLE_PROPERTIES()
            SERIALIZABLE_PROPERTY(L"application", applicationDescription)
        END_JSON_SERIALIZABLE_PROPERTIES()

        FABRIC_FIELDS_01(applicationDescription);

        ApplicationDescription applicationDescription;
    };

    class ModelV2Test
    {
    public:

        std::wstring GetTestFilesDirectory()
        {
            auto folder = Path::Combine(Directory::GetCurrentDirectory(), TestFilesDirectory);

            if (!Directory::Exists(folder))
            {
                std::wstring unitTestsFolder;
#if !defined(PLATFORM_UNIX)
                expect(Environment::ExpandEnvironmentStringsW(L"%_NTTREE%\\FabricUnitTests", unitTestsFolder)) << "ExpandEnvironmentStringsW" << fatal;
#else
                expect(Environment::ExpandEnvironmentStringsW(L"%_NTTREE%/FabricUnitTests", unitTestsFolder)) << "ExpandEnvironmentStringsW" << fatal;
#endif
                return Path::Combine(unitTestsFolder, TestFilesDirectory);
            }
            else
            {
                return folder;
            }
        }

        void ReadFileContents(std::wstring const &fileName, ByteBufferUPtr &bytes)
        {
            File testFile;
            auto error = testFile.TryOpen(fileName, FileMode::Open, FileAccess::Read, FileShare::None, FileAttributes::Normal);
            expect(error.IsSuccess()) << Common::formatString("TryOpen {0} failed: {1}", fileName, error) << fatal;

            std::int64_t size = 0;
            error = testFile.GetSize(size);
            expect(error.IsSuccess()) << Common::formatString("GetSize {0} failed: {1}", fileName, error) << fatal;

            bytes = std::make_unique<ByteBuffer>(size);

            Win32ULong bytesRead;
            error = testFile.TryRead2(bytes->data(), static_cast<int>(size), bytesRead);
            expect(error.IsSuccess()) << Common::formatString("TryRead2 failed: {0}", error) << fatal;
        }

    };

    namespace ModelV2TestSuite
    {
    struct Cases : ModelV2Test
    {
        void ApplicationDescriptionTest();
        void ResourceNameValidationTest();
        void VolumeRefTest();
    };

    void Cases::ApplicationDescriptionTest()
    {
        auto testFilesFolder = GetTestFilesDirectory();
        expect(Directory::Exists(testFilesFolder)) << Common::formatString("Test files directory {0} does not exist", testFilesFolder) << fatal;

        auto testFiles = Directory::GetFiles(testFilesFolder);
        expect(!(testFiles.empty())) << fatal;
        for (auto &fileName : testFiles)
        {
            ByteBufferUPtr bytes;
            ReadFileContents(Path::Combine(testFilesFolder, fileName), bytes);

            Application application;

            auto error = JsonHelper::Deserialize(application, bytes);
            expect(error.IsSuccess()) << fatal;

            error = application.applicationDescription.TryValidate(fileName);           
            if (StringUtility::ContainsCaseInsensitive<std::wstring>(fileName, L"invalid"))
            {
                expect(!(error.IsSuccess())) << Common::formatString(error.Message) << fatal;
            }
            else
            {
                expect(error.IsSuccess()) << Common::formatString(error.Message) << fatal;
            }

            // Serialize and then deserialize to stream
            std::vector<std::byte> buffer;
            expect(FabricSerializer::Serialize(&application, buffer).IsSuccess()) << fatal;

            Application deserialized;
            expect(FabricSerializer::Deserialize(deserialized, buffer).IsSuccess()) << fatal;
            // AutoScalingPolicy equality compares pointer identities, not the serialized values.
            std::vector<std::byte> roundTrip;
            expect(FabricSerializer::Serialize(&deserialized, roundTrip).IsSuccess()) << fatal;
            expect(roundTrip == buffer) << fatal;
        }
    }

    void Cases::ResourceNameValidationTest()
    {
        ResourceDescription description(*Constants::ModelV2ReservedDnsNameCharacters);

        description.Name = L"myService";
        auto error = description.TryValidate(L"");
        expect(error.IsSuccess()) << Common::formatString(description.Name) << fatal;

        description.Name = L"myService.myApp";
        error = description.TryValidate(L"");
        expect(!(error.IsSuccess())) << Common::formatString(description.Name) << fatal;
    }

#if !defined(PLATFORM_UNIX)

    void Cases::VolumeRefTest()
    {
        IndependentVolumeRef volRef(L"myVol", L"c:\\");
        expect(volRef.TryValidate(L"").IsSuccess()) << fatal;
    
        volRef.Test_SetDestinationPath(L"c:");
        expect(volRef.TryValidate(L"").IsSuccess()) << fatal;

        volRef.Test_SetDestinationPath(L"c:\\path");
        expect(volRef.TryValidate(L"").IsSuccess()) << fatal;

        volRef.Test_SetDestinationPath(L"c");
        expect(!(volRef.TryValidate(L"").IsSuccess())) << fatal;

        volRef.Test_SetDestinationPath(L"/data");        
        expect(!(volRef.TryValidate(L"").IsSuccess())) << fatal;
    }

#endif

    static const boost::ut::suite<"ModelV2TestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "ModelV2TestSuite/ApplicationDescriptionTest"_test = [] { Cases().ApplicationDescriptionTest(); };
        "ModelV2TestSuite/ResourceNameValidationTest"_test = [] { Cases().ResourceNameValidationTest(); };
#if !defined(PLATFORM_UNIX)
        "ModelV2TestSuite/VolumeRefTest"_test = [] { Cases().VolumeRefTest(); };
#endif
    };
    }
}

