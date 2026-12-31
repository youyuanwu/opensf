// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Expression.h"
#include <stddef.h>
#include "Common/OperationResult.h"
#include "Common/Operators.h"
#include <stdio.h>

import std;
import opensf.common.strings;

using namespace Common;

std::vector<OperatorSPtr>* Expression::CreateOperators()
{
    std::vector<OperatorSPtr>* operators = new std::vector<OperatorSPtr>();
    operators->reserve(16);
    operators->push_back(std::make_shared<LiteralOperator>(1, L"("));
    operators->push_back(std::make_shared<LiteralOperator>(1, L")"));
    operators->push_back(std::make_shared<BooleanOperator>(2, L"||"));
    operators->push_back(std::make_shared<BooleanOperator>(3, L"&&"));
    operators->push_back(std::make_shared<ComparisonOperator>(4, L"=="));
    operators->push_back(std::make_shared<ComparisonOperator>(4, L"!="));
    operators->push_back(std::make_shared<ComparisonOperator>(4, L">="));
    operators->push_back(std::make_shared<ComparisonOperator>(4, L"<="));
    operators->push_back(std::make_shared<ComparisonOperator>(4, L"<"));
    operators->push_back(std::make_shared<ComparisonOperator>(4, L">"));
    operators->push_back(std::make_shared<ComparisonOperator>(4, L"^P"));
    operators->push_back(std::make_shared<ComparisonOperator>(4, L"!^P"));
    operators->push_back(std::make_shared<ComparisonOperator>(4, L"^"));
    operators->push_back(std::make_shared<ComparisonOperator>(4, L"!^"));
    operators->push_back(std::make_shared<ComparisonOperator>(4, L"~"));
    operators->push_back(std::make_shared<BooleanOperator>(6, L"!"));
    return operators;
}

std::vector<OperatorSPtr>* Expression::operators_ = Expression::CreateOperators();
OperatorSPtr* Expression::Sentinal = new OperatorSPtr(std::make_shared<LiteralOperator>(0, L"Dummy"));

ExpressionSPtr Expression::ReadToken(std::wstring const& expression, std::size_t & start)
{
    if (start > expression.size())
    {
        return nullptr;
    }

    std::size_t i;
    for (i = start; i < expression.size(); i++)
    {
        wchar_t c = expression[i];
        if (!((c >= L'A' && c <= L'Z') || (c >= L'a' && c <= 'z') || (c >= L'0' && c <= L'9')))
        {
            std::size_t j = i;
            if (ReadOperator(expression, j) != nullptr)
            {
                break;
            }
        }
    }

    std::wstring token = expression.substr(start, i - start);
    StringUtility::TrimSpaces(token);
    start = i;
    
    if (token.size() == 0)
    {
        return nullptr;
    }

    return std::make_shared<Expression>(std::make_shared<LiteralOperator>(5, token));
}

OperatorSPtr Expression::ReadOperator(std::wstring const& expression, std::size_t & start)
{
	  for (OperatorSPtr const & op : *operators_)
    {
        if (op->Match(expression, start))
        {
            return op;
        }
    }
    return nullptr;
}

bool Expression::Process(std::stack<ExpressionSPtr> & tokens, std::stack<OperatorSPtr> & operators)
{
    if (tokens.size() < 2)
    {
        return false;
    }

    OperatorSPtr op = operators.top();
    operators.pop();

    ExpressionSPtr result = std::make_shared<Expression>(op);
    result->rightChild_ = tokens.top();

    if (result->rightChild_ == nullptr)
    {
        return false;
    }

    tokens.pop();

    result->leftChild_ = tokens.top();
    if (op->Op != L"!" && result->leftChild_ == nullptr)
    {
        return false;
    }

    if (op->Op == L"~" && result->leftChild_->IsLiteral && result->rightChild_->IsLiteral 
        && (result->leftChild_->op_->Op.compare(L"FDPolicy") == 0))
    {
        result->FDPolicy_ = result->rightChild_->op_->Op;
    }
    else if (result->leftChild_ != nullptr && !result->leftChild_->FDPolicy.empty())
    {
        result->FDPolicy_ = result->leftChild_->FDPolicy;
    }
    else if (result->rightChild_ != nullptr && !result->rightChild_->FDPolicy.empty())
    {
        result->FDPolicy_ = result->rightChild_->FDPolicy;
    }

    if (op->Op == L"~" && result->leftChild_->IsLiteral && result->rightChild_->IsLiteral
        && (result->leftChild_->op_->Op.compare(L"PlacePolicy") == 0))
    {
        result->PlacePolicy_ = result->rightChild_->op_->Op;
    }
    else if (result->leftChild_ != nullptr && !result->leftChild_->PlacePolicy.empty())
    {
        result->PlacePolicy_ = result->leftChild_->PlacePolicy;
    }
    else if (result->rightChild_ != nullptr && !result->rightChild_->PlacePolicy.empty())
    {
        result->PlacePolicy_ = result->rightChild_->PlacePolicy;
    }

    tokens.pop();

    tokens.push(result);

    return true;
}

ExpressionSPtr Expression::Build(std::wstring const& expression)
{
    if (expression.size() == 0)
    {
        return std::make_shared<Expression>(std::make_shared<LiteralOperator>(0, L"true"));
    }

    std::stack<ExpressionSPtr> tokens;
    std::stack<OperatorSPtr> operators;

    operators.push(*Sentinal);

    std::size_t start = 0;
    bool isToken = true;
    bool forPrimary = false;

    while (isToken || start < expression.size())
    {
        if (isToken)
        {
            ExpressionSPtr token = ReadToken(expression, start);
            if (token != nullptr)
            {
                tokens.push(token);
            }
        }
        else
        {
            start = expression.find_first_not_of(L" \t\r\n", start);
            OperatorSPtr op = ReadOperator(expression, start);
            if (op == nullptr || op->IsInvalid)
            {
                return nullptr;
            }
            if (op->Op == L"(")
            {
                operators.push(op);
            }
            else if (op->Op == L")")
            {
                while (!operators.empty() && operators.top()->Op != L"(")
                {
                    if (!Process(tokens, operators))
                    {
                        return nullptr;
                    }
                }
                if (operators.empty())
                {
                    return nullptr;
                }
                operators.pop();
                isToken = true;
            }
            else if (op->Op == L"!")
            {
                operators.push(op);
                tokens.push(nullptr);
            }
            else
            {
                if (!forPrimary && op->ForPrimary)
                {
                    forPrimary = true;
                }

                while (operators.top()->Level >= op->Level)
                {
                    if (!Process(tokens, operators))
                    {
                        return nullptr;
                    }
                }
                operators.push(op);
            }
        }
        isToken = !isToken;

    }

    while (operators.size() > 1)
    {
        if (!Process(tokens, operators))
        {
            return nullptr;
        }
    }

    if (tokens.size() != 1)
    {
        return nullptr;
    }

    if (forPrimary)
    {
        tokens.top()->forPrimary_ = true;
    }

    return tokens.top();
}

OperationResult Expression::Evaluate(std::map<std::wstring, std::wstring> params, bool forPrimary)
{
    return op_->Evaluate(params, leftChild_, rightChild_, forPrimary);
}

bool Expression::Evaluate(std::map<std::wstring, std::wstring> params, std::wstring & error, bool forPrimary)
{
    OperationResult result  = Evaluate(params, forPrimary);
    if (result.IsError())
    {
        error = result.Literal;
        return false;
    }
    else if (result.IsNonLiteral())
    {
        return result.NonLiteral;
    }
    else 
    {
        return result.Literal == L"true";
    }
}
