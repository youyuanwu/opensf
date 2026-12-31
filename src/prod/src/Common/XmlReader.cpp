// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/XmlReader.h"
#include <stddef.h>
#include "Common/ComProxyXmlLiteReader.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Path.h"
#include "Common/StringLiteral.h"
#include "Common/Utility.h"
#include "Common/XmlException.h"
#include "Common/XmlWriter.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Common;

StringLiteral const TraceType_XmlReader = "XmlReader";

ErrorCode XmlReader::Create(std::wstring const & fileName, /* [out] */ XmlReaderUPtr & reader)
{
    ComProxyXmlLiteReaderUPtr liteReader;

    auto uncPath = Path::ConvertToNtPath(fileName);

    auto error = ComProxyXmlLiteReader::Create(uncPath, liteReader);
    if (!error.IsSuccess()) { return error; } 

    reader = std::move(std::make_unique<XmlReader>(liteReader));
    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode XmlReader::ReadXmlFile(
    std::wstring const & fileName,
    std::wstring const & rootElementName,
    std::wstring const & namespaceUri,
    /* [out] */ std::wstring & xmlContent)
{
    auto error = ErrorCode(ErrorCodeValue::Success);

    try
    {
        XmlReaderUPtr xmlReader;
        error = XmlReader::Create(fileName, xmlReader);
        if (error.IsSuccess())
        {
            xmlReader->StartElement(rootElementName, namespaceUri, false);
            xmlContent = xmlReader->ReadOuterXml();
        }
    }
    catch(XmlException e)
    {
        error = e.Error;
    }

    if (!error.IsSuccess())
    {
        WriteWarning(
            TraceType_XmlReader,
            "ReadXmlFile Failed: ErrorCode={0}, FileName={1}, RootElement={2}, NamespaceUri={3}",
            error,
            fileName,
            rootElementName,
            namespaceUri);
    }

    return error;
}

XmlReader::XmlReader(ComProxyXmlLiteReaderUPtr & xmlLiteReader)
    : liteReader_(std::move(xmlLiteReader)),
    attrValues_()
{
}

XmlReader::~XmlReader()
{
}


bool XmlReader::IsStartElement(std::wstring const & localName, std::wstring const & namespaceUri, bool readAttrs)
{
    XmlNodeType nodeType = MoveToContent();
    bool success;

    if (nodeType == ::XmlNodeType_Element)
    {
        success = ((GetLocalName() == localName) && (GetNamespaceUri() == namespaceUri));
    }
    else
    {
        success = false;
    }

    if (success && readAttrs)
    {
        ReadAttributes();
    }

    return success;
}

void XmlReader::StartElement(std::wstring const & localName, std::wstring const & namespaceUri, bool readAttrs)
{
    XmlNodeType nodeType = MoveToContent();

    if (nodeType != ::XmlNodeType_Element)
    {
        ThrowInvalidContent(::XmlNodeType_Element, nodeType);
    }

    std::wstring nodeLocalName = GetLocalName();
    std::wstring nodeNamespaceUri = GetNamespaceUri();

    if ((nodeLocalName != localName) || (nodeNamespaceUri != namespaceUri))
    {
        ThrowInvalidContent(
            GetFullyQualifiedName(localName, namespaceUri),
            GetFullyQualifiedName());
    }

    if (readAttrs)
    {
        ReadAttributes();
    }
}

void XmlReader::ReadStartElement()
{
    ReadContent(::XmlNodeType_Element);
}

void XmlReader::ReadEndElement()
{
    ReadContent(::XmlNodeType_EndElement);
}

void XmlReader::ReadElement()
{
    ::XmlNodeType nodeType = MoveToContent();
    if (nodeType != ::XmlNodeType_Element)
    {
        ThrowInvalidContent(::XmlNodeType_Element, nodeType);
    }

    if (IsEmptyElement())
    {
        Read();
    }
    else
    {
        Read();
        ReadEndElement();
    }
}

void XmlReader::MoveToNextElement()
{
    ::XmlNodeType nodeType = GetNodeType();
     Read(nodeType);
}

void XmlReader::SkipElement(std::wstring const & localName, std::wstring const & namespaceUri, bool isOptional)
{
    if (isOptional && !IsStartElement(localName, namespaceUri, false)) return;

    StartElement(localName, namespaceUri, false);
    if (IsEmptyElement())
    {
        Read();
    }
    else
    {
        bool foundMatchingEndElement = false;
        UINT startDepth = GetDepth();
        UINT endDepth;
        ::XmlNodeType nodeType;

        while(Read(nodeType))
        {
            if (nodeType == ::XmlNodeType_EndElement)
            {
                endDepth = GetDepth();
#if !defined(PLATFORM_UNIX)
                if (endDepth == (startDepth + 1))
#else
                if (endDepth == startDepth)
#endif
                {
                    Read();
                    foundMatchingEndElement = true;
                    break;
                }
            }
        }

        if (!foundMatchingEndElement)
        {
            ThrowUnexpectedEOF(L"SkipElement");
        }
    }
}

bool XmlReader::HasAttribute(std::wstring const & attrName, std::wstring const & namespaceUri)
{
    auto iter = attrValues_.find(GetFullyQualifiedName(namespaceUri, attrName));
    return (iter != attrValues_.end());
}

std::wstring XmlReader::ReadAttributeValue(std::wstring const & attrName, std::wstring const & namespaceUri, bool trim)
{
    std::wstring key = GetFullyQualifiedName(namespaceUri, attrName);

    auto iter = attrValues_.find(key);
    if (iter == attrValues_.end())
    {
        ThrowInvalidContent(L"Attribute: " + key, L"none");
    }

    std::wstring retval = iter->second;
    if (trim)
    {
        StringUtility::TrimWhitespaces(retval);
    }

    return retval;
}

std::wstring XmlReader::ReadElementValue(bool trim)
{
    std::wstring retval;
    ::XmlNodeType nodeType = GetNodeType();
    bool done = false;
    while(!done)
    {
        switch(nodeType)
        {
        case XmlNodeType_Whitespace:
        case XmlNodeType_CDATA:
        case XmlNodeType_Text:
            {
                retval.append(GetValue());
                break;
            }
        case XmlNodeType_Element:
        case XmlNodeType_EndElement:
            {
                done = true;
                break;
            }
        };

        if (!done)
        {
            done = !Read(nodeType);
        }
    };

    if (trim)
    {
        StringUtility::TrimWhitespaces(retval);
    }

    return retval;
}

std::wstring XmlReader::ReadOuterXml()
{
    ::XmlNodeType nodeType = MoveToContent();
    if (nodeType != ::XmlNodeType_Element)
    {
        ThrowInvalidContent(::XmlNodeType_Element, nodeType);
    }

    ComPointer<IStream> memoryStream;
    memoryStream.SetNoAddRef(ComProxyXmlLiteWriter::CreateMemoryStream());
    if (!memoryStream)
    {
        ThrowIfNotSuccess(E_FAIL, L"Create XML memory stream");
    }

    ComPointer<IXmlWriterOutput> writerOutput;
    auto hr = ::CreateXmlWriterOutputWithEncodingName(memoryStream.GetRawPointer(), NULL, L"utf-16", writerOutput.InitializationAddress());
    ThrowIfNotSuccess(hr, L"CreateXmlWriterOutputWithEncodingName");
    
    ComPointer<IUnknown> comPointer;
    hr = writerOutput->QueryInterface(IID_IUnknown, reinterpret_cast<void**>(comPointer.InitializationAddress()));
    ThrowIfNotSuccess(hr, L"writerOutput->QueryInterface");

    XmlWriterUPtr xmlWriterUPtr;
    auto errorCode = XmlWriter::Create(comPointer, xmlWriterUPtr, false);
    ThrowIfNotSuccess(errorCode, L"XmlWriter::Create");

    xmlWriterUPtr->WriteNode(*this, false);
    xmlWriterUPtr->Flush();

    STATSTG streamData = {0};
    hr = memoryStream->Stat(&streamData, STATFLAG_NONAME);
    ThrowIfNotSuccess(hr, L"memoryStream->Stat");
    auto const size = streamData.cbSize.QuadPart;
    if (!std::in_range<ULONG>(size) || size % sizeof(wchar_t) != 0)
    {
        throw XmlException(ErrorCode(ErrorCodeValue::XmlInvalidContent));
    }

    LARGE_INTEGER position{};
    hr = memoryStream->Seek(position, STREAM_SEEK_SET, nullptr);
    ThrowIfNotSuccess(hr, L"memoryStream->Seek");

    std::wstring result(size / sizeof(wchar_t), L'\0');
    ULONG read = 0;
    hr = memoryStream->Read(result.data(), static_cast<ULONG>(size), &read);
    ThrowIfNotSuccess(hr, L"memoryStream->Read");
    if (read != size)
    {
        throw XmlException(ErrorCode(ErrorCodeValue::XmlInvalidContent));
    }
    return result;
}

void XmlReader::Read()
{
    ::XmlNodeType nodeType;
    Read(nodeType);
}

::XmlNodeType XmlReader::MoveToContent()
{
    ::XmlNodeType nodeType = GetNodeType();

    bool done = false;
    while(!done)
    {
        switch(nodeType)
        {
        case ::XmlNodeType_Text:
        case ::XmlNodeType_CDATA:
        case ::XmlNodeType_Element:
        case ::XmlNodeType_EndElement:
            {
                done = true;
                break;
            }

        case ::XmlNodeType_Attribute:
            {
                done = true;
                MoveToElement();
                nodeType = ::XmlNodeType_Element;
                break;
            }

        default:
            {
                done = !Read(nodeType);
                if (done)
                {
                    ThrowUnexpectedEOF(L"MoveToContent"); 
                }
                break;
            }
        }
    };

    return nodeType;
}

void XmlReader::ReadContent(::XmlNodeType contentType)
{
    ::XmlNodeType nodeType = MoveToContent();
    if (nodeType != contentType)
    {
        ThrowInvalidContent(contentType, nodeType);
    }

    Read();
}

void XmlReader::ReadAttributes()
{
    attrValues_.clear();

    bool attrFound = MoveToFirstAttribute();
    bool doMoveToElement = attrFound;
    while(attrFound)
    {
        attrValues_.insert(
            std::make_pair(
            GetFullyQualifiedName(), 
            GetValue()));
        attrFound = MoveToNextAttribute();
    }

    if (doMoveToElement)
    {
        MoveToElement();
    }
}

std::wstring XmlReader::GetFullyQualifiedName()
{
    return GetFullyQualifiedName(GetNamespaceUri(), GetLocalName());
}

std::wstring XmlReader::GetFullyQualifiedName(std::wstring const & namespaceUri, std::wstring const & attrName)
{
    return std::wstring(namespaceUri + L":" + attrName);
}

UINT XmlReader::GetAttributeCount()
{
    UINT attributeCount;
    auto error = liteReader_->GetAttributeCount(attributeCount);
    ThrowIfNotSuccess(error);

    return attributeCount;
}

UINT XmlReader::GetDepth()
{
    UINT depth;
    auto error = liteReader_->GetDepth(depth);
    ThrowIfNotSuccess(error);

    return depth;
}

UINT XmlReader::GetLineNumber()
{
    UINT lineNumber;
    auto error = liteReader_->GetLineNumber(lineNumber);
    ThrowIfNotSuccess(error);

    return lineNumber;
}

UINT XmlReader::GetLinePosition()
{
    UINT linePosition;
    auto error = liteReader_->GetLinePosition(linePosition);
    ThrowIfNotSuccess(error);

    return linePosition;
}

std::wstring XmlReader::GetLocalName()
{
    std::wstring localName;
    auto error = liteReader_->GetLocalName(localName);
    ThrowIfNotSuccess(error);

    return localName;
}

std::wstring XmlReader::GetNamespaceUri()
{
    std::wstring namespaceUri;
    auto error = liteReader_->GetNamespaceUri(namespaceUri);
    ThrowIfNotSuccess(error);

    return namespaceUri;
}

::XmlNodeType XmlReader::GetNodeType()
{
    ::XmlNodeType nodeType;

    auto error = liteReader_->GetNodeType(nodeType);
    ThrowIfNotSuccess(error);

    return nodeType;
}

std::wstring XmlReader::GetPrefix()
{
    std::wstring prefix;
    auto error = liteReader_->GetPrefix(prefix);
    ThrowIfNotSuccess(error);

    return prefix;
}

std::wstring XmlReader::GetQualifiedName()
{
    std::wstring qualifiedName;
    auto error = liteReader_->GetQualifiedName(qualifiedName);
    ThrowIfNotSuccess(error);

    return qualifiedName;
}

std::wstring XmlReader::GetValue()
{
    std::wstring value;
    auto error = liteReader_->GetValue(value);
    ThrowIfNotSuccess(error);

    return value;
}

void XmlReader::MoveToElement()
{
    auto error = liteReader_->MoveToElement();
    ThrowIfNotSuccess(error);
}

bool XmlReader::MoveToFirstAttribute()
{
    bool success;
    auto error = liteReader_->MoveToFirstAttribute(success);
    ThrowIfNotSuccess(error);

    return success;
}

bool XmlReader::MoveToNextAttribute()
{
    bool success;
    auto error = liteReader_->MoveToNextAttribute(success);
    ThrowIfNotSuccess(error);

    return success;
}

bool XmlReader::Read(/* [out] */ ::XmlNodeType & nodeType)
{
    bool isEOF;
    auto error = liteReader_->Read(nodeType, isEOF);
    ThrowIfNotSuccess(error);

    // any movement of the reader will clear the current attribute map
    // to read attributes, reader must be positioned on the element node
    if (attrValues_.size() > 0) { attrValues_.clear(); }

    return !isEOF;
}

bool XmlReader::IsEmptyElement()
{
    return liteReader_->IsEmptyElement();
}

void XmlReader::ThrowUnexpectedEOF(std::wstring const & operationName)
{
    WriteError(
        TraceType_XmlReader,
        "Unexpected EOF in {0}. InputName={1}",
        operationName,
        liteReader_->InputName);

    throw XmlException(ErrorCode(ErrorCodeValue::XmlUnexpectedEndOfFile));
}

void XmlReader::ThrowInvalidContent(::XmlNodeType expectedContentType, ::XmlNodeType actualContentType)
{
    UINT lineNo = GetLineNumber();
    UINT linePos = GetLinePosition();

    WriteError(
        TraceType_XmlReader,
        "Invalid content type, expected {0}, found {1}. Input={2}, Line={3}, Position={4}",
        expectedContentType,
        actualContentType,
        liteReader_->InputName,
        lineNo,
        linePos);

    throw XmlException(ErrorCode(ErrorCodeValue::XmlInvalidContent));
}

void XmlReader::ThrowInvalidContent(std::wstring const & expectedContent, std::wstring const & actualContent)
{
    UINT lineNo = GetLineNumber();
    UINT linePos = GetLinePosition();

    WriteError(
        TraceType_XmlReader,
        "Invalid content, expected {0}, found {1}. Input={2}, Line={3}, Position={4}",
        expectedContent,
        actualContent,
        liteReader_->InputName,
        lineNo,
        linePos);

    throw XmlException(ErrorCode(ErrorCodeValue::XmlInvalidContent));
}

void XmlReader::ThrowIfNotSuccess(HRESULT hr, std::wstring const& operationNAme)
{
    if (hr != S_OK)
    {
        WriteError(
            TraceType_XmlReader,
            "{0} failed. HRESULT={1}",
            operationNAme,
            hr);
        ThrowIfNotSuccess(ErrorCode::FromHResult(hr));
    }
}

void XmlReader::ThrowIfNotSuccess(ErrorCode const & error, std::wstring const& operationNAme)
{
    if (!error.IsSuccess())
    {
        WriteError(
            TraceType_XmlReader,
            "{0} failed. ErrorCode={1}",
            operationNAme,
            error);
        throw XmlException(error);
    }
}

void XmlReader::ThrowIfNotSuccess(ErrorCode const & error)
{
    if (!error.IsSuccess())
    {
        throw XmlException(error);
    }
}

