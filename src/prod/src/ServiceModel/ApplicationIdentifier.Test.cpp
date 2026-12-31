// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/ApplicationIdentifier.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/StringLiteral.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace ServiceModelTests
{
    using namespace Common;
    using namespace ServiceModel;

    StringLiteral const TestSource("ApplicationIdentifierTest");

    class ApplicationIdentifierTest
    {
    protected:
        void VerifyToString(ApplicationIdentifier const & appId, std::wstring const & expectedToString);
        void VerifyConversion(ApplicationIdentifier const & appId);
    };

    namespace ApplicationIdentifierTestSuite
    {
    struct Cases : ApplicationIdentifierTest
    {
        void ToStringTest();
        void ConversionTest();
        void ComparisionTest();
    };

    void Cases::ToStringTest()
    {
        VerifyToString(ApplicationIdentifier(), L"");
        VerifyToString(ApplicationIdentifier(L"CalculatorApp", 0), L"CalculatorApp_App0");
        VerifyToString(ApplicationIdentifier(L"MyAppType", 23), L"MyAppType_App23");
        VerifyToString(ApplicationIdentifier(L"My_AppType", 23), L"My_AppType_App23");
        VerifyToString(ApplicationIdentifier(L"My_AppType_App23", 23), L"My_AppType_App23_App23");
    }


    void Cases::ConversionTest()
    {
        VerifyConversion(ApplicationIdentifier());
        VerifyConversion(ApplicationIdentifier(L"CalculatorApp", 0));
        VerifyConversion(ApplicationIdentifier(L"MyAppType", 23));
        VerifyConversion(ApplicationIdentifier(L"My_AppType", 23));
        VerifyConversion(ApplicationIdentifier(L"My_AppType_App23", 23));

        ApplicationIdentifier convertedAppId;
        auto error = ApplicationIdentifier::FromString(L"SomeThing", convertedAppId);
        expect(error.IsError(ErrorCodeValue::InvalidArgument)) << "ApplicationIdentifier::FromString(SomeThing)" << fatal;

        error = ApplicationIdentifier::FromString(L"SomeThing_App", convertedAppId);
        expect(error.IsError(ErrorCodeValue::InvalidArgument)) << "ApplicationIdentifier::FromString(SomeThing_App)" << fatal;

        error = ApplicationIdentifier::FromString(L"SomeThing_AppX", convertedAppId);
        expect(error.IsError(ErrorCodeValue::InvalidArgument)) << "ApplicationIdentifier::FromString(SomeThing_AppX)" << fatal;

        error = ApplicationIdentifier::FromString(L"SomeThing_AppX_App345", convertedAppId);
        expect(error.IsSuccess()) << "ApplicationIdentifier::FromString(SomeThing_AppX_App345)" << fatal;

        error = ApplicationIdentifier::FromString(L"SomeThing_App0_App1", convertedAppId);
        expect(error.IsSuccess()) << "ApplicationIdentifier::FromString(SomeThing_App0_App1)" << fatal;
        expect(convertedAppId.ApplicationNumber == 1) << "convertedAppId.ApplicationNumber == 1" << fatal;

        error = ApplicationIdentifier::FromString(L"SomeThing_App0_AppX", convertedAppId);
        expect(error.IsError(ErrorCodeValue::InvalidArgument)) << "ApplicationIdentifier::FromString(SomeThing_App0_AppX)" << fatal;
    }



    void Cases::ComparisionTest()
    {
        expect(ApplicationIdentifier() < ApplicationIdentifier(L"MyAppType",0)) << Common::formatString("{0}", L"ApplicationIdentifier() < ApplicationIdentifier(L\"MyAppType\",0)") << fatal;
        expect(!(ApplicationIdentifier(L"MyAppType",0) < ApplicationIdentifier(L"MyAppType",0))) << Common::formatString("{0}", L"ApplicationIdentifier(L\"MyAppType\",0) < ApplicationIdentifier(L\"MyAppType\",0)") << fatal;
        expect(ApplicationIdentifier(L"MyAppType",0) < ApplicationIdentifier(L"MyAppType",3)) << Common::formatString("{0}", L"ApplicationIdentifier(L\"MyAppType\",0) < ApplicationIdentifier(L\"MyAppType\",3)") << fatal;
        expect(!(ApplicationIdentifier(L"ZyAppType",3) < ApplicationIdentifier(L"MyAppType",3))) << Common::formatString("{0}", L"ApplicationIdentifier(L\"MyAppType\",5) < ApplicationIdentifier(L\"MyAppType\",3)") << fatal;
    }

    static const boost::ut::suite<"ApplicationIdentifierTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "ApplicationIdentifierTestSuite/ToStringTest"_test = [] { Cases().ToStringTest(); };
        "ApplicationIdentifierTestSuite/ConversionTest"_test = [] { Cases().ConversionTest(); };
        "ApplicationIdentifierTestSuite/ComparisionTest"_test = [] { Cases().ComparisionTest(); };
    };
    }

    void ApplicationIdentifierTest::VerifyToString(ApplicationIdentifier const & appId, std::wstring const & expectedToString)
    {
        expect(appId.ToString() == expectedToString) << fatal;
    }

    void ApplicationIdentifierTest::VerifyConversion(ApplicationIdentifier const & originalAppId)
    {
        std::wstring originalAppIdString = originalAppId.ToString();

        ApplicationIdentifier convertedAppId;
        auto error = ApplicationIdentifier::FromString(originalAppIdString, convertedAppId);
        expect(error.IsSuccess()) << "ApplicationIdentifier::FromString" << fatal;
        std::wstring convertedAppIdString = convertedAppId.ToString();

        Trace.WriteNoise(TestSource, "OriginalAppIdString={0}, ConvertedAppIdString={1}", error);

        expect(originalAppId == convertedAppId) << "OriginalAppId == ConvertedAppId" << fatal;
        expect(convertedAppId == originalAppId) << "ConvertedAppId == OriginalAppId" << fatal;
        expect(originalAppIdString == convertedAppIdString) << "OriginalAppIdString == ConvertedAppIdString" << fatal;
    }

}
