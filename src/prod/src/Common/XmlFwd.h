#pragma once

#include <memory>

namespace Common
{
    class XmlReader;
    class XmlWriter;

    using XmlReaderUPtr = std::unique_ptr<XmlReader>;
    using XmlWriterUPtr = std::unique_ptr<XmlWriter>;
}
