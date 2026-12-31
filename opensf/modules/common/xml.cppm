module;

#include "Common/VariableArgument.h"
#include "Common/XmlException.h"
#include "Common/XmlReader.h"
#include "Common/XmlWriter.h"

export module opensf.common.xml;
import std;

// Parse the shared XML template bodies here, before consumers use delayed parsing.
template bool Common::XmlReader::ReadAttributeValueAs(
    std::wstring const &, std::wstring const &);
template Common::ErrorCode Common::XmlWriter::WriteNumericAttribute(
    std::wstring const &, int &, std::wstring const &, std::wstring const &);

export using ::XmlNodeType;

export namespace Common
{
    using ::Common::ComProxyXmlLiteReader;
    using ::Common::ComProxyXmlLiteReaderUPtr;
    using ::Common::XmlException;
    using ::Common::XmlReader;
    using ::Common::XmlReaderUPtr;
    using ::Common::XmlWriter;
    using ::Common::XmlWriterUPtr;
}
