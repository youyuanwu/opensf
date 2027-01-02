// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <cassert>
#include <map>
#include <memory>
#include <stddef.h>
#include <string>
#include <vector>
#include "Common/AssertWF.h"
#include "Common/FormatHandler.h"
#include "Common/Guid.h"
#include "Common/LogLevel.h"
#include "Common/macro.h"
#include "Common/StringLiteral.h"
#include "Common/TraceChannelType.h"
#include "Common/TraceDescriptors.h"
#include "Common/TraceKeywords.h"
#include "Common/TraceSinkType.h"
#include "Common/TraceTaskCodes.h"
#include "Common/TypeTraits.h"

namespace Common
{
    class DateTime;
    class TraceSinkFilter;

    class TraceEvent
    {
        DENY_COPY(TraceEvent);

    public:
        static const int TextEvents = 4;
        static const int PerTaskEventBits = 8;
        static const int PerTaskEvents = (1 << PerTaskEventBits);
        static const size_t MaxFieldsPerEvent = 32; // ETW has a limitation of 128.

        static std::uint16_t GenerateContextSequenceId(size_t count = 1)
        {
            std::uint16_t id = ++ContextSequenceId;
            return (id << 8) + static_cast<std::uint16_t>(count);
        }

        TraceEvent(
            TraceTaskCodes::Enum taskId,
            StringLiteral taskName,
            std::uint16_t eventId,
            StringLiteral eventName,
            LogLevel::Enum level,
            TraceChannelType::Enum channel,
            TraceKeywords::Enum keywords,
            StringLiteral format,
            TraceProviderHandle etwHandle,
            TraceSinkFilter & consoleFilter);

        static StringLiteral GetIdFieldName()
        {
            return "id";
        }

        static StringLiteral GetTypeFieldName()
        {
            return "type";
        }

        static StringLiteral GetTextFieldName()
        {
            return "text";
        }

        static StringLiteral GetContextSequenceIdFieldName()
        {
            return "contextSequenceId";
        }

        std::uint16_t GetGlobalId() const
        {
            return descriptor_.Id;
        }

        std::uint16_t GetLocalId() const
        {
            return (GetGlobalId() & (TraceEvent::PerTaskEvents - 1));
        }

        StringLiteral GetName() const
        {
            return eventName_;
        }

        StringLiteral GetTaskName() const
        {
            return taskName_;
        }

        size_t GetFieldCount() const
        {
            return fieldCount_;
        }

        bool IsChildEvent() const
        {
            return isChildEvent_;
        }

        bool HasIdField() const
        {
            return hasId_;
        }

        StringLiteral GetFormat() const
        {
            return format_;
        }

        bool IsETWSinkEnabled() const;

        bool IsFileSinkEnabled() const;

        bool IsConsoleSinkEnabled() const
        {
            return filterStates_[TraceSinkType::Console];
        }
#if defined(PLATFORM_UNIX)
        // TODO - Following code will be removed once fully transitioned to structured traces in Linux
        bool IsLinuxStructuredTracesEnabled() const
        {
            return enableLinuxStructuredTrace_;
        }
#endif

        void Write(TraceDataDescriptor * data);

        template<class T>
        void WriteToTextSink(T const & a0, std::wstring const & data, bool useConsole, bool useFile, bool useETW)
        {
            WriteToTextSinkInternal(HasIdField() ? wformatString(a0) : std::wstring(), data, useConsole, useFile, useETW);
        }

        template<>
        void WriteToTextSink<std::wstring>(std::wstring const & a0, std::wstring const & data, bool useConsole, bool useFile, bool useETW)
        {
            WriteToTextSinkInternal(HasIdField() ? a0 : std::wstring(), data, useConsole, useFile, useETW);
        }

        template<>
        void WriteToTextSink<Guid>(Guid const & a0, std::wstring const & data, bool useConsole, bool useFile, bool useETW)
        {
            WriteToTextSinkInternal(HasIdField() ? a0.ToString() : std::wstring(), data, useConsole, useFile, useETW);
        }

        void WriteTextEvent(StringLiteral type, std::wstring const & id, std::wstring const & text, bool useETW, bool useFile, bool useConsole);

        template<class T>
        void AddEventField(std::string & format, std::string const & name, size_t & index)
        {
            RegisterField<T>(name, index, &format);
        }

        template<class T>
        void AddEventField(StringLiteral name, size_t & index)
        {
            RegisterField<T>(name.begin(), index, nullptr);
        }

        template<class T>
        void AddEventMetadataFields(size_t & index)
        {
            ASSERT_IF(fieldCount_ != 0, "Metadata fields should be added first");
            T::AddMetadataFields(*this, index);
        }

        void AddContextSequenceField(std::string const & name);

#if defined(PLATFORM_UNIX)
        // TODO - Following code will be removed once fully transitioned to structured traces in Linux
        void RefreshEnableLinuxStructuredTraces(bool enabled);
#endif

        void RefreshFilterStates(TraceSinkType::Enum sinkType, TraceSinkFilter const & filter);

#pragma region( AddField )
        template<class T>
        void AddField(std::string const & name)
        {
            AddFieldTraits<T>::AddField(*this, name);
        }

        std::string AddMapField(std::string const & name, StringLiteral mapName)
        {
            assert(mapName.size() > 0);
            AddFieldDescription(name);

            return std::string();
        }

        template<class T>
        struct AddFieldTraits
        {
            static void AddField(TraceEvent & traceEvent, std::string const & name)
            {
#if !defined(PLATFORM_UNIX)
                __if_not_exists (T::WriteToEtw)
                {
                    // Check if there is an overload for AddField() below for the type that is being traced
                    static_assert(false, "WriteToEtw not implemented");
                }
#endif

                traceEvent.AddContextSequenceField(name);
            }
        };

        template<class ChildT>
        struct AddFieldTraits<std::vector<ChildT>>
        {
            static void AddField(TraceEvent & traceEvent, std::string const & name)
            {
#if !defined(PLATFORM_UNIX)
                __if_not_exists (ChildT::WriteToEtw)
                {
					// Check if there is an overload for AddField() below for the type that is being traced
                    static_assert(false, "WriteToEtw not implemented");
                }
#endif

                traceEvent.AddContextSequenceField(name);
            }
        };

        template<class KeyT, class ValueT>
        struct AddFieldTraits<std::map<KeyT, ValueT>>
        {
            static void AddField(TraceEvent & traceEvent, std::string const & name)
            {
#if !defined(PLATFORM_UNIX)
                __if_not_exists (ValueT::WriteToEtw)
                {
					// Check if there is an overload for AddField() below for the type that is being traced
                    static_assert(false, "WriteToEtw not implemented");
                }
#endif

                traceEvent.AddContextSequenceField(name);
            }
        };

        template<class ChildT>
        struct AddFieldTraits<std::vector<std::unique_ptr<ChildT>>>
        {
            static void AddField(TraceEvent & traceEvent, std::string const & name)
            {
#if !defined(PLATFORM_UNIX)
                __if_not_exists (ChildT::WriteToEtw)
                {
					// Check if there is an overload for AddField() below for the type that is being traced
                    static_assert(false, "WriteToEtw not implemented");
                }
#endif

                traceEvent.AddContextSequenceField(name);
            }
        };

        template<class ChildT>
        struct AddFieldTraits<std::vector<std::shared_ptr<ChildT>>>
        {
            static void AddField(TraceEvent & traceEvent, std::string const & name)
            {
#if !defined(PLATFORM_UNIX)
                __if_not_exists (ChildT::WriteToEtw)
                {
					// Check if there is an overload for AddField() below for the type that is being traced
                    static_assert(false, "WriteToEtw not implemented");
                }
#endif

                traceEvent.AddContextSequenceField(name);
            }
        };

        struct ScalarField
        {
            static void AddField(TraceEvent & traceEvent, std::string const & name)
            {
                traceEvent.AddFieldDescription(name);
            }
        };

        template<> struct AddFieldTraits<std::string> : ScalarField {};
        template<> struct AddFieldTraits<StringLiteral> : ScalarField {};
        template<> struct AddFieldTraits<std::wstring> : ScalarField {};
        template<> struct AddFieldTraits<wchar_t const *> : ScalarField {};
        template<> struct AddFieldTraits<WStringLiteral> : ScalarField {};
        template<> struct AddFieldTraits<char> : ScalarField {};
        template<> struct AddFieldTraits<std::uint8_t> : ScalarField {};
        template<> struct AddFieldTraits<std::int16_t> : ScalarField {};
        template<> struct AddFieldTraits<std::uint16_t> : ScalarField {};
        template<> struct AddFieldTraits<std::int32_t> : ScalarField {};
        template<> struct AddFieldTraits<std::uint32_t> : ScalarField {};
        template<> struct AddFieldTraits<std::int64_t> : ScalarField {};
        template<> struct AddFieldTraits<std::uint64_t> : ScalarField {};
        template<> struct AddFieldTraits<float> : ScalarField {};
        template<> struct AddFieldTraits<double> : ScalarField {};
        template<> struct AddFieldTraits<bool> : ScalarField {};
        template<> struct AddFieldTraits<Guid> : ScalarField {};
        template<> struct AddFieldTraits<DateTime> : ScalarField {};
#pragma endregion

    private:
        template<class T>
        void RegisterField(std::string const & name, size_t & index, std::string * format)
        {
            __if_exists (IMPLEMENTS(T, AddField))
            {
                size_t oldIndex = index;
                size_t oldCount = fieldCount_;
                std::string innerFormat = T::AddField(*this, name);
                if (format)
                {
                    ExpandArgument(*format, innerFormat, index);
                }
                else
                {
                    index += innerFormat.empty() ? 1 : CountArguments(innerFormat);
                }
                ASSERT_IF(index - oldIndex != fieldCount_ - oldCount,
                    "Invalid number of arguments added {0}/{1} for {2}",
                    index - oldIndex, fieldCount_ - oldCount, eventName_);
            }
            __if_not_exists (IMPLEMENTS(T, AddField))
            {
                AddField<T>(name);
                index++;
            }
        }

        void WriteToTextSinkInternal(std::wstring const & id, std::wstring const & data, bool useConsole, bool useFile, bool useETW);

        static size_t CountArguments(std::string const & format);

        static void UpdateArgument(std::string & format, size_t oldIndex, size_t newIndex);

        void ExpandArgument(std::string & format, std::string const & innerFormat, size_t & index);

        void AddFieldDescription(std::string const & name);

        TraceEventDescriptor descriptor_;
        size_t fieldCount_ = 0;

        StringLiteral taskName_;
        StringLiteral eventName_;
        StringLiteral format_;

        LogLevel::Enum level_;
        bool hasId_;
        bool isText_;
        bool isChildEvent_;

        bool filterStates_[3];
        int samplingRatio_;
        std::uint64_t testKeyword_;

        static int SamplingCount;
        static std::uint16_t ContextSequenceId;
        static std::uint64_t AdminChannelKeywordMask;
        static std::uint64_t DebugChannelKeywordMask;
        static std::uint64_t AnalyticChannelKeywordMask;
        static std::uint64_t OperationalChannelKeywordMask;

        static std::uint64_t InitializeTestKeyword();

        TraceProviderHandle etwHandle_;
        TraceSinkFilter & consoleFilter_;

#if defined(PLATFORM_UNIX)
        // TODO - Following code will be removed once fully transitioned to structured traces in Linux
        bool enableLinuxStructuredTrace_;
#endif
    };
}
