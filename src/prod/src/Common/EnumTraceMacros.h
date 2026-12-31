#pragma once

#include "Common/Global.h"

// Definitions for enum implementations that import opensf.common.tracing
// or include Common/TraceEventWriter.h.
#define BEGIN_ENUM_STRUCTURED_TRACE( enumClassName ) \
    void Trace::WriteTo(Common::TextWriter& w, Common::FormatOptions const&) const \
    { \
        w << enum_; \
    } \
    std::string Trace::AddField(Common::TraceEvent & traceEvent, std::string const & name) \
    { \
        return traceEvent.AddMapField(name, #enumClassName); \
    } \
    void Trace::FillEventData(Common::TraceEventContext & context) const \
    { \
        static_assert(sizeof(enumClassName::Enum) <= sizeof(unsigned int), "enum size larger than uint"); \
        context.WriteCopy<unsigned int>(static_cast<unsigned int>(enum_)); \
    } \
    Common::Global<Trace::Initializer> Trace::GlobalInitializer = Common::make_global<Trace::Initializer>(); \
    Trace::Initializer::Initializer() \
    { \

#define END_ENUM_STRUCTURED_TRACE( enumClassName ) \
    } \

#define ADD_ENUM_MAP_VALUE( enumClassName, enumValue ) \
    { \
        std::string tmp; \
        Common::StringWriterA(tmp).Write("{0}", (enumValue)); \
        static_assert(sizeof(enumClassName::Enum) <= sizeof(unsigned int), "enum size larger than uint"); \
        Common::TraceProvider::StaticInit_Singleton()->AddMapValue(#enumClassName, static_cast<unsigned int>(enumValue), tmp); \
    } \

#define ADD_FLAGS_MAP_VALUE( enumClassName, enumValue ) \
    { \
        std::string tmp; \
        Common::StringWriterA(tmp).Write("{0}", (enumValue)); \
        static_assert(sizeof(enumClassName::Enum) <= sizeof(unsigned int), "enum size larger than uint"); \
        Common::TraceProvider::StaticInit_Singleton()->AddBitMapValue(#enumClassName, static_cast<unsigned int>(enumValue), tmp); \
    } \

#define ADD_ENUM_MAP_VALUE_RANGE( enumClassName, enumStart, enumEnd ) \
    static_assert(sizeof(enumClassName::Enum) <= sizeof(unsigned int), "enum size larger than uint"); \
    for (enumClassName::Enum e = (enumStart); e <= (enumEnd); e = static_cast<enumClassName::Enum>(static_cast<unsigned int>(e)+1)) \
    ADD_ENUM_MAP_VALUE( enumClassName, e ) \

#define ADD_CASTED_ENUM_MAP_VALUE( enumClassName, enumValue ) \
    ADD_ENUM_MAP_VALUE( enumClassName, static_cast<enumClassName::Enum>(enumValue) ) \

#define ADD_CASTED_ENUM_MAP_VALUE_RANGE( enumClassName, enumStart, enumEnd ) \
    ADD_ENUM_MAP_VALUE_RANGE( enumClassName, static_cast<enumClassName::Enum>(enumStart), static_cast<enumClassName::Enum>(enumEnd) ) \

#define ENUM_STRUCTURED_TRACE( enumClassName, enumStart, enumEnd) \
    BEGIN_ENUM_STRUCTURED_TRACE( enumClassName ) \
    ADD_ENUM_MAP_VALUE_RANGE( enumClassName, enumStart, enumEnd ) \
    END_ENUM_STRUCTURED_TRACE( enumClassName )

#define ADD_FLAGS_MAP_VALUE_RANGE( enumClassName, enumZeroValue, enumStart, enumEnd ) \
    ADD_FLAGS_MAP_VALUE( enumClassName, enumZeroValue ) \
    static_assert(sizeof(enumClassName::Enum) <= sizeof(unsigned int), "enum size larger than uint"); \
    static_assert(enumStart > 0 && static_cast<unsigned int>(enumEnd) <= (1U << 31), "Invalid flags enum start/end values"); \
    for (enumClassName::Enum e = (enumStart); e <= (enumEnd); e = static_cast<enumClassName::Enum>(static_cast<unsigned int>(e) << 1)) \
    ADD_FLAGS_MAP_VALUE( enumClassName, e ) \

#define FLAGS_STRUCTURED_TRACE( enumClassName, enumZeroValue, enumStart, enumEnd ) \
    BEGIN_ENUM_STRUCTURED_TRACE( enumClassName ) \
    ADD_FLAGS_MAP_VALUE_RANGE( enumClassName, enumZeroValue, enumStart, enumEnd ) \
    END_ENUM_STRUCTURED_TRACE( enumClassName )

#define BEGIN_ENUM_TO_TEXT( enumClassName ) \
    void WriteToTextWriter(Common::TextWriter & w, Enum const & e) \
    { \
        switch (e) \
        { \

#define ADD_ENUM_TO_TEXT_VALUE( enumValue ) \
        case enumValue: w << #enumValue; return; \

#define END_ENUM_TO_TEXT( enumClassName ) \
        }; \
        static_assert(sizeof(enumClassName::Enum) <= sizeof(unsigned int), "enum size larger than uint"); \
        w.Write("0x{0:x}", static_cast<unsigned int>(e)); \
    } \

#define BEGIN_FLAGS_TO_TEXT( enumClassName, noneValueName ) \
    void WriteToTextWriter(Common::TextWriter & w, Enum const & e) \
    { \
        if (e == noneValueName) { w << #noneValueName; return; } \
        Enum flags = e; \
        bool isAnyFlagSet = false; \

#define ADD_FLAGS_TO_TEXT_VALUE( enumValue ) \
        if (flags & enumValue) { \
            if (isAnyFlagSet) { w << '|'; } \
            w << #enumValue; \
            flags &= ~enumValue; \
            isAnyFlagSet = true; \
        } \

#define END_FLAGS_TO_TEXT( enumClassName ) \
    static_assert(sizeof(enumClassName::Enum) <= sizeof(unsigned int), "enum size larger than uint"); \
        if (flags != 0) { \
            if (isAnyFlagSet) { w << '|'; } \
            w.Write("0x{0:x}", static_cast<unsigned int>(flags)); \
        } \
    }
