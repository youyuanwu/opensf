module;

// TextWriter::Write instantiates vector<VariableArgument> during module compilation.
#include "Common/VariableArgument.h"
#include "Common/TextWriter.h"
#include "Common/Formatter.h"
#include "Common/FormatHandler.h"

export module opensf.common.formatting;

// Keep the same declarations and linkage as callers using the Common headers.
export namespace Common
{
    using ::Common::FormatOptions;
    using ::Common::null_format;
    using ::Common::TextWriter;
    using ::Common::StringWriter;
    using ::Common::StringWriterA;
    using ::Common::VariableArgument;
    using ::Common::operator<<;
    using ::Common::formatString;
    using ::Common::wformatString;
}
