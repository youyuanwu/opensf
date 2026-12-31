// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/OperationResult.h"

#include "Expression.h"
#include "Operators.h"

import std;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    class ExpressionParserTest
    {
    };

    namespace ExpressionParserTestSuite
    {
    struct Cases : ExpressionParserTest
    {
        void EmptyString();
        void ComparisonOperatorTest();
        void BooleanOperatorTest();
        void InvalidExpressionTest();
    };

    void Cases::EmptyString()
    {
        std::wstring error;
        std::map<std::wstring, std::wstring> params;
        params.insert(std::make_pair<std::wstring, std::wstring>(L"A", L"5"));

        ExpressionSPtr compiledExpression = Expression::Build(L"");
        bool result = compiledExpression->Evaluate(params, error);
        expect(result) << fatal;
        expect(error == L"") << fatal;
    }

    void Cases::ComparisonOperatorTest()
    {
        ExpressionSPtr compiledExpression = Expression::Build(L"a == 5");
        std::map<std::wstring, std::wstring> params;
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"5"));
        OperationResult result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"6"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"3"));
        std::wstring error;
        bool boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        params.clear();
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        compiledExpression = Expression::Build(L"a == alpha");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"6"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"alpha"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"beta"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        compiledExpression = Expression::Build(L"a != 5");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"6"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"5"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"3"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        compiledExpression = Expression::Build(L"a != alpha");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"alpha"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"6"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"beta"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        compiledExpression = Expression::Build(L"a >= 5");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"5"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"4"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"3"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        compiledExpression = Expression::Build(L"a > 5");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"6"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"5"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"3"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        compiledExpression = Expression::Build(L"a < 5");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"4"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"5"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"3"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        compiledExpression = Expression::Build(L"a <= 5");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"5"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"6"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"3"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        compiledExpression = Expression::Build(L"!(a > 5)");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"5"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"6"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"3"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        // operator ^ for string
        compiledExpression = Expression::Build(L"a ^ Str");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"String"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"Str"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"tring"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"Str"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        // operator ^ for Uri
        compiledExpression = Expression::Build(L"FaultDomain ^ fd:/DC0");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"FaultDomain", L"fd:/DC0/Rack0/Shelf0"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"FaultDomain", L"fd:/DC0/Rack0"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"FaultDomain", L"fd:/DC0"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"FaultDomain", L"fd:/DC00/Rack0"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        // operator !^ for Uri
        compiledExpression = Expression::Build(L"FaultDomain !^ fd:/DC0");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"FaultDomain", L"fd:/DC0/Rack0"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"FaultDomain", L"fd:/DC0"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"FaultDomain", L"fd:/DC1"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        // operator ^P for Uri
        compiledExpression = Expression::Build(L"FaultDomain ^P fd:/DC0");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"FaultDomain", L"fd:/DC0/Rack0"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"FaultDomain", L"fd:/DC00/Rack0"));
        result = compiledExpression->Evaluate(params);
        // the result is true because ^P is skipped when evaluate for regular (non-primary) value
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        result = compiledExpression->Evaluate(params, true);
        // the result is false when evaluate for primary value
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        // numberic inputs are invalid for ^ 
        compiledExpression = Expression::Build(L"FaultDomain ^ 5");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"FaultDomain", L"55"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        // operator ~ for FDPolicy
        compiledExpression = Expression::Build(L"FaultDomain ^P fd:/DC0 && FDPolicy ~ Nonpacking");
        expect(compiledExpression->FDPolicy == L"Nonpacking") << fatal;

        compiledExpression = Expression::Build(L"FDPolicy ~ Ignore && a == 5 ");
        expect(compiledExpression->FDPolicy == L"Ignore") << fatal;

        compiledExpression = Expression::Build(L"PlacePolicy ~ NonPartially ");
        expect(compiledExpression->PlacePolicy == L"NonPartially") << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"5"));
        result = compiledExpression->Evaluate(params, error);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;
    }

    void Cases::BooleanOperatorTest()
    {
        ExpressionSPtr compiledExpression = Expression::Build(L"a == 5 && b != 6");
        std::map<std::wstring, std::wstring> params;
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"5"));
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"5"));
        OperationResult result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"6"));
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"6"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        std::wstring error;
        bool boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        compiledExpression = Expression::Build(L"a == 5 || b != 6");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"5"));
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"5"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"6"));
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"6"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;

        params.clear();
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"6"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"6"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        compiledExpression = Expression::Build(L"(a == 5) == (b == 5)");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"5"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"b", L"5"));
        error = L"";
        boolResult = compiledExpression->Evaluate(params, error);
        expect(L"" != error) << fatal;
        expect(!(boolResult)) << fatal;

        compiledExpression = Expression::Build(L"! (a == 5)");

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"6"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(result.NonLiteral) << fatal;

        params.clear();
        params.insert(std::make_pair<std::wstring, std::wstring>(L"a", L"5"));
        result = compiledExpression->Evaluate(params);
        expect(result.IsNonLiteral()) << fatal;
        expect(!(result.NonLiteral)) << fatal;
    }

    void Cases::InvalidExpressionTest()
    {
        expect(Expression::Build(L"(abc") == nullptr) << fatal;

        expect(Expression::Build(L"abc)") == nullptr) << fatal;

        expect(Expression::Build(L"1==") == nullptr) << fatal;

        expect(Expression::Build(L"==1") == nullptr) << fatal;

        expect(Expression::Build(L"==") == nullptr) << fatal;

        expect(Expression::Build(L"!") == nullptr) << fatal;

        expect(Expression::Build(L"!a && !") == nullptr) << fatal;

        expect(Expression::Build(L"a!Param)") == nullptr) << fatal;

        expect(Expression::Build(L"()var") == nullptr) << fatal;
    }

    static const boost::ut::suite<"ExpressionParserTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "ExpressionParserTestSuite/EmptyString"_test = [] { Cases().EmptyString(); };
        "ExpressionParserTestSuite/ComparisonOperatorTest"_test = [] { Cases().ComparisonOperatorTest(); };
        "ExpressionParserTestSuite/BooleanOperatorTest"_test = [] { Cases().BooleanOperatorTest(); };
        "ExpressionParserTestSuite/InvalidExpressionTest"_test = [] { Cases().InvalidExpressionTest(); };
    };
    }
}
