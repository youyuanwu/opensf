module;

#include "Common/XmlException.h"
#include "Common/XmlReader.h"
#include "Common/XmlWriter.h"

export module opensf.common.xml;

export using ::XmlNodeType;

export namespace Common
{
    using ::Common::XmlException;
    using ::Common::XmlReader;
    using ::Common::XmlReaderUPtr;
    using ::Common::XmlWriter;
    using ::Common::XmlWriterUPtr;
}
