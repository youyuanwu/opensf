module;

#include <magic_enum/magic_enum.hpp>
#include <type_traits>
#include <utility>

#include "Common/VariableArgument.h"
#include "Common/TextWriter.h"
#include "Common/Formatter.h"
#include "Common/FormatHandler.h"
#include "Common/StdFormat.h"

export module opensf.common.formatting;

export namespace opensf
{
    using ::opensf::as_text;
}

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

    template <typename E> requires std::is_enum_v<E>
    void WriteEnum(TextWriter & writer, E value)
    {
        auto name = magic_enum::enum_name(value);
        if (name.empty())
        {
            writer << +std::to_underlying(value);
            return;
        }

        writer.WriteBuffer(name.data(), name.size());
    }
}
