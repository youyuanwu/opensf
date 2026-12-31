// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ConfigSection.h"
#include <stddef.h>
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Global.h"
#include "Common/ScopedHeap.h"
#include "ServiceModel/SchemaNames.h"

import std;
import opensf.fabrictypes;
import opensf.common.xml;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Common;
using namespace ServiceModel;

ConfigSection::ConfigSection()
    : Name(),
    Parameters()
{
}

ConfigSection::ConfigSection(ConfigSection const & other)
    : Name(other.Name),
    Parameters(other.Parameters)
{
}

ConfigSection::ConfigSection(ConfigSection && other)
    : Name(std::move(other.Name)),
    Parameters(std::move(other.Parameters))
{
}

ConfigSection const & ConfigSection::operator = (ConfigSection const & other)
{
    if (this != &other)
    {
        this->Name = other.Name;
        this->Parameters = other.Parameters;
    }

    return *this;
}

ConfigSection const & ConfigSection::operator = (ConfigSection && other)
{
    if (this != &other)
    {
        this->Name = std::move(other.Name);
        this->Parameters = std::move(other.Parameters);
    }

    return *this;
}

bool ConfigSection::operator == (ConfigSection const & other) const
{
    bool equals = true;

    equals = StringUtility::AreEqualCaseInsensitive(this->Name, other.Name);
    if (!equals) { return equals; }

    equals = this->Parameters.size() == other.Parameters.size();
    if (!equals) { return equals; }

    for(auto iter1 = this->Parameters.cbegin(); iter1 != this->Parameters.cend(); ++iter1)
    {
        auto iter2 = other.Parameters.find(iter1->first);
        if (iter2 == other.Parameters.end()) { return false; }

        equals = iter1->second == iter2->second;
        if (!equals) { return equals; }
    }

    return equals;
}

bool ConfigSection::operator != (ConfigSection const & other) const
{
    return !(*this == other);
}

void ConfigSection::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("ConfigSection {");
    w.Write("Name = {0},", Name);

    w.Write("Parameters = {");
    for(auto iter = Parameters.cbegin(); iter != Parameters.cend(); ++ iter)
    {
        w.WriteLine("{0},",*iter);
    }
    w.Write("}");

    w.Write("}");
}

void ConfigSection::ReadFromXml(XmlReaderUPtr const & xmlReader)
{
    clear();

    // ensure that we are positioned on <ConfigSection 
    xmlReader->StartElement(
        *SchemaNames::Element_ConfigSection, 
        *SchemaNames::Namespace);

    // Section Name=""
    this->Name = xmlReader->ReadAttributeValue(*SchemaNames::Attribute_Name);

    if (xmlReader->IsEmptyElement())
    {
        // <Section ... />
        xmlReader->ReadElement();
    }
    else
    {
        // <Section ...>
        xmlReader->ReadStartElement();

        bool done = false;
        while(!done)
        {
            // <Parameter ... >
            if (xmlReader->IsStartElement(
                *SchemaNames::Element_ConfigParameter,
                *SchemaNames::Namespace,
                false))
            {
                ConfigParameter parameter;
                parameter.ReadFromXml(xmlReader);
                std::wstring parameterName(parameter.Name);

                if (!TryAddParameter(std::move(parameter)))
                {
                    Trace.WriteError(
                        "Common",
                        L"XMlParser",
                        "Parameter {0} with a different name than existing parameters in the section. Input={1}, Line={2}, Position={3}",
                        parameterName,
                        xmlReader->FileName,
                        xmlReader->GetLineNumber(),
                        xmlReader->GetLinePosition());

                    throw XmlException(ErrorCode(ErrorCodeValue::XmlInvalidContent));
                }
            }
            else
            {
                done = true;
            }
        }

        // </Section>
        xmlReader->ReadEndElement();
    }
}

void ConfigSection::ToPublicApi(/* [in] */ ScopedHeap & heap, /* [out] */ FABRIC_CONFIGURATION_SECTION & publicSection) const
{
    publicSection.Name = heap.AddString(this->Name);

    auto publicParameterList = heap.AddItem<FABRIC_CONFIGURATION_PARAMETER_LIST>();
    publicSection.Parameters = publicParameterList.GetRawPointer();

    auto parameterCount = this->Parameters.size();
    publicParameterList->Count = static_cast<decltype(publicParameterList->Count)>(parameterCount);

    if (parameterCount > 0)
    {
        auto publicItems = heap.AddArray<FABRIC_CONFIGURATION_PARAMETER>(parameterCount);
        publicParameterList->Items = publicItems.GetRawArray();

        std::size_t ix = 0;
        for(auto iter = this->Parameters.cbegin(); iter != this->Parameters.cend(); ++iter)
        {
            iter->second.ToPublicApi(heap, publicItems[ix]);
            ++ix;
        }
    }
}

bool ConfigSection::TryAddParameter(ConfigParameter && parameter)
{
    std::wstring parameterName(parameter.Name);

    auto iter = this->Parameters.find(parameterName);
    if (iter != this->Parameters.end())
    {
        return false;   
    }
    else
    {
        this->Parameters.insert(std::make_pair(std::move(parameterName), std::move(parameter)));
        return true;
    }
}

void ConfigSection::Set(ConfigParameter && parameter)
{
    std::wstring parameterName(parameter.Name);

    auto iter = this->Parameters.find(parameterName);
    if (iter != this->Parameters.end())
    {
        iter->second = std::move(parameter);
    }
    else
    {
        this->Parameters.insert(std::make_pair(std::move(parameterName), std::move(parameter)));
    }
}

void ConfigSection::clear()
{
    this->Name.clear();
    this->Parameters.clear();
}

void ConfigSection::Merge(ConfigSection const & other)
{
    for(auto otherParamIter = other.Parameters.cbegin();
        otherParamIter != other.Parameters.cend();
        ++otherParamIter)
    {
        this->Parameters[otherParamIter->first] = otherParamIter->second;
    }
}
