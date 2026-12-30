// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include "Common/XmlImports.h"
#include <memory>
#include <string>
#include "Common/ErrorCode.h"
#include "Common/macro.h"
#include "Common/TextTraceComponent.h"
#include "Common/TraceTaskCodes.h"

namespace Common
{
    class ComProxyXmlLiteReader;
    typedef std::unique_ptr<ComProxyXmlLiteReader> ComProxyXmlLiteReaderUPtr;

    // wraps methods of XmlLite IXmlReader
    class ComProxyXmlLiteReader :
        TextTraceComponent<TraceTaskCodes::Common>
    {
        DENY_COPY(ComProxyXmlLiteReader)

    public:
        ComProxyXmlLiteReader(ComPointer<IXmlReader> reader);
        ~ComProxyXmlLiteReader();

        static ErrorCode Create(
            std::wstring const & inputName,
            ComProxyXmlLiteReaderUPtr & xmlLiteReader);

        static ErrorCode Create(
            std::wstring const & inputName,
            IStream *inputStream,
            ComProxyXmlLiteReaderUPtr & xmlLiteReader);

#if defined(PLATFORM_UNIX)
        static ErrorCode Create(
            const char *xmlString,
            ComProxyXmlLiteReaderUPtr & xmlLiteReader);
#endif

        ErrorCode GetAttributeCount(UINT & attributeCount);
        ErrorCode GetDepth(UINT & depth);
        ErrorCode GetLineNumber(UINT & lineNumber);
        ErrorCode GetLinePosition(UINT & linePosition);
        ErrorCode GetLocalName(std::wstring & localName);
        ErrorCode GetNamespaceUri(std::wstring & namespaceUri);
        ErrorCode GetNodeType(::XmlNodeType & nodeType);
        ErrorCode GetPrefix(std::wstring & prefix);
        ErrorCode GetQualifiedName(std::wstring & qualifiedName);
        ErrorCode GetValue(std::wstring & value);
        bool IsEmptyElement();
        bool IsEOF();
        ErrorCode MoveToAttributeByName(std::wstring const & attrName, std::wstring const & namespaceUri, bool & attrFound);
        ErrorCode MoveToElement();
        ErrorCode MoveToFirstAttribute(bool & success);
        ErrorCode MoveToNextAttribute(bool & success);
        ErrorCode Read(::XmlNodeType & nodeType, bool & isEOF);

        __declspec (property(get=get_InputName)) std::wstring const & InputName;
        std::wstring const & get_InputName() const { return this->inputName_; }

        __declspec (property(get=get_XmlLiteReader)) ComPointer<IXmlReader> const & XmlLiteReader;
        ComPointer<IXmlReader> const & get_XmlLiteReader() const { return this->reader_; }

    private:
        ErrorCode SetInput(std::wstring const & inputName, ComPointer<IStream> const & stream);
        bool TryGetLineNumber(UINT & lineNumber);
        bool TryGetLinePosition(UINT & linePosition);
        ErrorCode ToErrorCode(HRESULT hr, std::wstring const & operationName);
        ErrorCode OnReaderError(HRESULT hr, std::wstring const & operationName);

    private:
        ComPointer<IXmlReader> reader_;
        std::wstring inputName_;
    };
}
