// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------
// CRC values are verified with http://www.sunshine2k.de/coding/javascript/crc/crc_js.html

#include "Common/crc.h"
#include "Common/StringLiteral.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    Common::StringLiteral const TraceType("crctest");
    namespace crctest
    {


    static void basic32()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::string s1("this is a test string");
        crc32 c1;
        c1.AddData(s1.c_str(), s1.length());
        Trace.WriteInfo(TraceType, "c1 = {0:x}", c1.Value());
        expect(c1.Value() == 0xFC86D6B5) << fatal;

        crc32 c1_2(s1.c_str(), s1.length());
        Trace.WriteInfo(TraceType, "c1_2 = {0:x}", c1_2.Value()); 
        expect(c1.Value() == c1_2.Value()) << fatal;

        std::string s2("this is a test strinf"); // s1 and s2 differs by a single bit
        crc32 c2(s2.c_str(), s2.length());
        Trace.WriteInfo(TraceType, "c2 = {0:x}", c2.Value()); 
        expect(c1.Value() != c2.Value()) << fatal;
        expect(c2.Value() == 0x8B81E623) << fatal;

        std::string s3("Garbled data@34@!@%@#"); // s3 is very different from s1 and s2
        crc32 c3;
        c3.AddData(s3.c_str(), s3.length());
        Trace.WriteInfo(TraceType, "c3 = {0:x}", c3.Value()); 
        expect(c1.Value() != c3.Value()) << fatal;
        expect(c2.Value() != c3.Value()) << fatal;
        expect(c3.Value() == 0x582D102A) << fatal;

        std::string s1_part2("this is a part 2 of s1");
        c1.AddData(s1_part2.c_str(), s1_part2.length());
        Trace.WriteInfo(TraceType, "c1 = {0:x}", c1.Value()); 
        expect(c1.Value() != c1_2.Value()) << fatal;
        expect(c1.Value() == 0x36AF107A) << fatal;

        c1_2.AddData(s1_part2.c_str(), s1_part2.length());
        Trace.WriteInfo(TraceType, "c1_2 = {0:x}", c1_2.Value()); 
        expect(c1.Value() == c1_2.Value()) << fatal;

        std::string s4 = s1 + s1_part2;
        crc32 c4;
        c4.AddData(s4.c_str(), s4.length());
        Trace.WriteInfo(TraceType, "c4 = {0:x}", c4.Value()); 
        expect(c1.Value() == c4.Value()) << fatal;

        std::string s5 = s2 + s1_part2; // s5 and s4 differs by a single bit
        crc32 c5;
        c5.AddData(s5.c_str(), s5.length());
        Trace.WriteInfo(TraceType, "c5 = {0:x}", c5.Value()); 
        expect(c1.Value() != c5.Value()) << fatal;
        expect(c5.Value() == 0xADDCFAAE) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void basic8()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::string s1("this is a test string");
        crc8 c1;
        c1.AddData(s1.c_str(), s1.length());
        Trace.WriteInfo(TraceType, "c1 = {0:x}", c1.Value());
        expect(c1.Value() == 0x17) << fatal;

        crc8 c1_2(s1.c_str(), s1.length());
        Trace.WriteInfo(TraceType, "c1_2 = {0:x}", c1_2.Value());
        expect(c1.Value() == c1_2.Value()) << fatal;

        std::string s2("this is a test strinf"); // s1 and s2 differs by a single bit
        crc8 c2(s2.c_str(), s2.length());
        Trace.WriteInfo(TraceType, "c2 = {0:x}", c2.Value());
        expect(c1.Value() != c2.Value()) << fatal;
        expect(c2.Value() == 0x10) << fatal;

        std::string s3("Garbled data@34@!@%@#"); // s3 is very different from s1 and s2
        crc8 c3;
        c3.AddData(s3.c_str(), s3.length());
        Trace.WriteInfo(TraceType, "c3 = {0:x}", c3.Value());
        expect(c1.Value() != c3.Value()) << fatal;
        expect(c2.Value() != c3.Value()) << fatal;
        expect(c3.Value() == 0x9f) << fatal;

        std::string s1_part2("this is a part 2 of s1");
        c1.AddData(s1_part2.c_str(), s1_part2.length());
        Trace.WriteInfo(TraceType, "c1 = {0:x}", c1.Value());
        expect(c1.Value() != c1_2.Value()) << fatal;
        expect(c1.Value() == 0x7C) << fatal;

        c1_2.AddData(s1_part2.c_str(), s1_part2.length());
        Trace.WriteInfo(TraceType, "c1_2 = {0:x}", c1_2.Value());
        expect(c1.Value() == c1_2.Value()) << fatal;

        std::string s4 = s1 + s1_part2;
        crc8 c4;
        c4.AddData(s4.c_str(), s4.length());
        Trace.WriteInfo(TraceType, "c4 = {0:x}", c4.Value());
        expect(c1.Value() == c4.Value()) << fatal;

        std::string s5 = s2 + s1_part2; // s5 and s4 differs by a single bit
        crc8 c5;
        c5.AddData(s5.c_str(), s5.length());
        Trace.WriteInfo(TraceType, "c5 = {0:x}", c5.Value());
        expect(c1.Value() != c5.Value()) << fatal;
        expect(c5.Value() == 0xC5) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static const boost::ut::suite<"crctest"> tests = []
    {
        using boost::ut::operator""_test;
        "crctest/basic32"_test = basic32;
        "crctest/basic8"_test = basic8;
    };
    }
}
