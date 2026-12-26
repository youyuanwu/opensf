module;

#include "Common/Trace.h"
#include "Common/TraceEvent.h"
#include "Common/TraceEventContext.h"
#include "Common/TextTraceWriter.h"

export module opensf.common.tracing;
export import opensf.common.formatting;

export using ::Trace;

export namespace Common
{
    using ::Common::TraceProvider;
    using ::Common::TraceEvent;
    using ::Common::TraceEventContext;
    using ::Common::TextTraceWriter;
    using ::Common::TextTraceComponent;
    using ::Common::TextLevelTraceWriter;
    using ::Common::TraceError;
    using ::Common::TraceWarning;
    using ::Common::TraceInfo;
    using ::Common::TraceNoise;
}
