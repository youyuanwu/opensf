// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TraceTextFileSink.h"
#include "Common/ProcessInfo.h"
#include <stddef.h>
#include "Common/AssertWF.h"
#include "Common/DateTime.h"
#include "Common/Environment.h"
#include "Common/File.h"
#include "Common/Global.h"
#include "Common/LogLevel.h"
#include "Common/OperationFlags.h"
#include "Common/Parse.h"
#include "Common/Path.h"
#include "Common/RwLock.h"
#include "Common/StringCollection.h"
#include "Common/StringLiteral.h"
#include "Common/TimeSpan.h"
#include "Common/TraceConsoleSink.h"

import std;
import opensf.common.strings;
import opensf.common.formatting;

namespace Common
{
    WStringLiteral const Extension(L".trace");

    int const TraceTextFileSink::DefaultMaxFilesToKeep = 3;
    std::int64_t const TraceTextFileSink::DefaultSizeCheckIntervalInMinutes = 5;

    Global<TraceTextFileSink> TraceTextFileSink::Singleton = make_global<TraceTextFileSink>();

    TraceTextFileSink::CleanupHelper::CleanupHelper()
    {
    }

    TraceTextFileSink::CleanupHelper::~CleanupHelper()
    {
        TraceTextFileSink::Singleton->Disable();
    }

    TraceTextFileSink::TraceTextFileSink()
        : enabled_(false),
        processNameOption_(L"e"),
        processIdOption_(L"p"),
        instanceIdOption_(L"i"),
        moduleOption_(L"m"),
        segmentHoursOption_(L"hr"),
        segmentMinutesOption_(L"min"),
        fileCountOption_(L"f"),
        segmentSizeOption_(L"sizemb"),
        file_(),
        lock_(),
        files_(),
        path_(),
        option_(),
        segmentTime_(0),
        sizeCheckTime_(0),
        maxSize_(0),
        sizeCheckIntervalInMinutes_(DefaultSizeCheckIntervalInMinutes)
    {
        static CleanupHelper cleanupHelper; // cleanupHelper destructor calls Disable().
    }

    void TraceTextFileSink::Disable()
    {
        AcquireWriteLock lock(lock_);
        this->enabled_ = false;
        this->CloseFile();
    }

    DateTime TraceTextFileSink::CalculateCheckTime(DateTime now, std::int64_t minutes)
    {
        std::int64_t ticks = (now + TimeSpan::FromMinutes(static_cast<double>(minutes))).Ticks;
        ticks -= (ticks % (TimeSpan::TicksPerMinute * minutes));

        return DateTime(ticks);
    }

    void TraceTextFileSink::PrivateSetPath(std::wstring const & path)
    {
        AcquireWriteLock lock(lock_);
        if (path_ != path)
        {
            path_ = path;
            CloseFile();
            
            enabled_ = (!path_.empty());
        }
    }

    void TraceTextFileSink::PrivateSetOption(std::wstring const & option)
    {
        AcquireWriteLock lock(lock_);
        if (option_ != option)
        {
            option_ = option;
            CloseFile();
        }
    }

    void TraceTextFileSink::CloseFile()
    {
        if (file_.IsValid())
        {
            file_.close();
        }
    }

    void TraceTextFileSink::OpenFile()
    {
        if (!enabled_)
        {
            return;
        }

        std::wstring fileName;
        if (StringUtility::EndsWithCaseInsensitive(path_, std::wstring(Extension.begin(), Extension.end())))
        {
            fileName = path_.substr(0, path_.size() - Extension.size());
        }
        else
        {
            fileName = path_;
        }

        StringCollection options;
        StringUtility::Split<std::wstring>(option_, options, L",");

        bool foundSegmentOption = false;
        DateTime now = DateTime::Now();
        segmentTime_ = DateTime::MaxValue;
        sizeCheckTime_ = DateTime::MaxValue;
        int maxFilesToKeep = DefaultMaxFilesToKeep;
        for (auto iter = options.begin(); iter != options.end(); iter++)
        {
            std::wstring const& option = *iter;
            if (option == processNameOption_)
            {
                std::wstring processPath;
                Environment::GetExecutableFileName(processPath);
                std::wstring processName = Path::GetFileName(processPath);
                StringUtility::Replace<std::wstring>(processName, L".", L"_");

                fileName += wformatString("-{0}", processName);
            }

            if (option == processIdOption_)
            {
                auto const pid = ProcessInfo::CurrentProcessId();
                fileName += wformatString("-{0}", pid);
            }

            if (option == instanceIdOption_)
            {
                std::int64_t ticks = DateTime::Now().Ticks;
                fileName += wformatString("-{0}", ticks);
            }

            if (option == moduleOption_)
            {
                std::wstring moduleFullName;
                Environment::GetCurrentModuleFileName(/*out*/moduleFullName);
                std::wstring moduleName = Path::GetFileNameWithoutExtension(moduleFullName);
                fileName.append(L"-");
                fileName.append(moduleName);
            }

            if (StringUtility::StartsWith(option, fileCountOption_))
            {
                if (option.size() > (fileCountOption_.size() + 1) && option[fileCountOption_.size()] == L':')
                {
                    std::wstring fileCountString = option.substr(fileCountOption_.size() + 1, option.size() - (fileCountOption_.size() + 1));
                    maxFilesToKeep = Int32_Parse(fileCountString);
                }
            }

            if (StringUtility::StartsWith(option, segmentHoursOption_))
            {
                ASSERT_IF(foundSegmentOption, "Trace file is already segemented on time or size.");
                if (option.size() > (segmentHoursOption_.size() + 1) && option[segmentHoursOption_.size()] == L':')
                {
                    std::wstring segmentTimeStringInHours = option.substr(segmentHoursOption_.size() + 1, option.size() - (segmentHoursOption_.size() + 1));
                    int segmentTimeInHours = Int32_Parse(segmentTimeStringInHours);
                    foundSegmentOption = true;
                    segmentTime_ = CalculateCheckTime(now, segmentTimeInHours * 60);
                }
            }

            if (StringUtility::StartsWith(option, segmentMinutesOption_))
            {
                ASSERT_IF(foundSegmentOption, "Trace file is already segemented on time or size.");
                if (option.size() > (segmentMinutesOption_.size() + 1) && option[segmentMinutesOption_.size()] == L':')
                {
                    std::wstring segmentTimeStringInMins = option.substr(segmentMinutesOption_.size() + 1, option.size() - (segmentMinutesOption_.size() + 1));
                    int segmentTimeInMins = Int32_Parse(segmentTimeStringInMins);
                    foundSegmentOption = true;
                    segmentTime_ = CalculateCheckTime(now, segmentTimeInMins);
                    fileName += TimeToFileNameSuffix(now);
                }
            }

            if (StringUtility::StartsWith(option, segmentSizeOption_))
            {
                ASSERT_IF(foundSegmentOption, "Trace file is already segemented on time or size.");
                if (option.size() > (segmentSizeOption_.size() + 1) && option[segmentSizeOption_.size()] == L':')
                {
                    Common::StringCollection sizeOptions;
                    std::wstring sizeOptionsString = option.substr(segmentSizeOption_.size() + 1, option.size() - (segmentSizeOption_.size() + 1));
                    StringUtility::Split<std::wstring>(sizeOptionsString, sizeOptions, L":");
                    
                    if (sizeOptions.size() > 0)
                    {
                        maxSize_ = Int64_Parse(sizeOptions[0]);
                        maxSize_ = maxSize_ * 1024 * 1024;
                        foundSegmentOption = true;
                    }

                    if (sizeOptions.size() > 1)
                    {
                        sizeCheckIntervalInMinutes_ = Int64_Parse(sizeOptions[0]);
                    }

                    sizeCheckTime_ = CalculateCheckTime(now, sizeCheckIntervalInMinutes_);
                    fileName += TimeToFileNameSuffix(now);
                }
            }
        } // foreach options

        fileName += wformatString("{0}", Extension);

        auto file = File::open(fileName, {FileMode::Create, FileAccess::Write, FileShare::Read});
        if (!file)
        {
            auto error = File::ToError(file.error());
            TraceConsoleSink::Write(LogLevel::Error, wformatString("Unable to open text trace file '{0}': {1}", fileName, error));
            throw std::runtime_error(formatString("Unable to open text trace file '{0}': {1}", fileName, error));
        }

        file_ = std::move(*file);
        files_.push_back(fileName);
        if (files_.size() > static_cast<std::size_t>(maxFilesToKeep))
        {
            File::Delete(files_[0], NOTHROW());
            files_.erase(files_.begin());
        }
    }

    std::wstring TraceTextFileSink::TimeToFileNameSuffix(DateTime const & now)
    {
        std::wstring result = wformatString("-{0:local}", now);
        return result.substr(0, 11) + L"-" + result.substr(12, 2) + L"-" + result.substr(15, 2);  
    }

    void TraceTextFileSink::PrivateWrite(StringLiteral taskName, StringLiteral eventName, LogLevel::Enum level, std::wstring const & id, std::wstring const & data)
    {
        DateTime now = DateTime::Now();

        std::string text;
        text.reserve(data.size() + 128);
        StringWriterA w(text);

        w.Write(now);
        w.Write(',');
        w.Write(level);
        w.Write(',');
        w.Write(ProcessInfo::CurrentThreadId());
        w.Write(',');
        w.Write(taskName);

        if (eventName.size() > 0)
        {
            w.Write('.');
            w.Write(eventName);
        }

        if (id.size() > 0)
        {
            w.Write('@');
            w.Write(id);
        }

        w.Write(',');
        w.WriteUnicodeBuffer(data);

        std::size_t newLineIndex = 0;
        while ((newLineIndex = text.find('\n', newLineIndex)) != std::string::npos)
        {
            text[newLineIndex] = '\t';
        }

        text.append("\r\n");

        AcquireWriteLock lock(lock_);
        {
            if (now > segmentTime_)
            {
                CloseFile();
            }

            if (now > sizeCheckTime_)
            {
                if (auto size = file_.size(); size && std::cmp_greater_equal(*size, maxSize_))
                {
                    CloseFile();
                }
                else
                {
                    sizeCheckTime_ = CalculateCheckTime(now, sizeCheckIntervalInMinutes_);
                }
            }

            if (!file_.IsValid())
            {
                OpenFile();
            }

            if (file_.IsValid())
            {
                file_.write_all(std::as_bytes(std::span(text)));
            }
        }
    }
}
