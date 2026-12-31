// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include <cstdint>
#include <kstatus.h>
#include "Common/MoveUPtr.h"
#include "Common/NtStatusInterop.h"
#include "Common/Stopwatch.h"
#include "Transport/MessageDeclarations.h"
#include "Transport/TcpTransportTypes.h"
#include "TestCommon.h"
#include <stdint.h>

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Transport
{
    using namespace Common;

    Common::StringLiteral const TraceType("MessageTests");
    namespace MessageTests
    {

    struct ExampleHeader : public MessageHeader<MessageHeaderId::Example>, public Serialization::FabricSerializable
    {
        ExampleHeader() {}
        ExampleHeader(std::wstring name, std::vector<std::int32_t> samples)
            : name_(std::move(name)), samples_(std::move(samples)) {}
        ExampleHeader(std::wstring name, std::vector<std::int32_t> samples, unsigned int seq)
            : name_(std::move(name)), samples_(std::move(samples)), seq_(seq) {}

        FABRIC_FIELDS_03(name_, samples_, seq_);

        std::wstring const & Name() const { return name_; }
        std::vector<std::int32_t> const & Samples() const { return samples_; }
        unsigned int Seq() const { return seq_; }

    private:
        std::wstring name_;
        std::vector<std::int32_t> samples_;
        unsigned int seq_;
    };

    struct ExampleHeader2 : public MessageHeader<MessageHeaderId::Example2>, public Serialization::FabricSerializable
    {
        ExampleHeader2() {}
        ExampleHeader2(std::wstring key, std::wstring value)
            : key_(std::move(key)), value_(std::move(value)) {}
        ExampleHeader2(std::wstring key, std::wstring value, unsigned int seq)
            : key_(key), value_(value), seq_(seq) {}

        FABRIC_FIELDS_03(key_, value_, seq_);

        std::wstring const & Key() const { return key_; }
        std::wstring const & Value() const { return value_; }
        unsigned int Seq() const { return seq_; }

    private:
        std::wstring key_;
        std::wstring value_;
        unsigned int seq_;
    };

    struct ExampleHeader3 : public MessageHeader<MessageHeaderId::Example3>, public Serialization::FabricSerializable
    {
        ExampleHeader3() { }
        ExampleHeader3(std::wstring key, std::wstring value)
            : key_(std::move(key)), value_(std::move(value)) {}
        ExampleHeader3(std::wstring key, std::wstring value, unsigned int seq)
            : key_(std::move(key)), value_(std::move(value)), seq_(seq) {}

        FABRIC_FIELDS_03(key_, value_, seq_);

        std::wstring const & Key() const { return key_; }
        std::wstring const & Value() const { return value_; }
        unsigned int Seq() const { return seq_; }

    private:
        std::wstring key_;
        std::wstring value_;
        unsigned int seq_;
    };

    class MessageBodyExample : public Serialization::FabricSerializable
    {
    public:
        MessageBodyExample() {}
        MessageBodyExample(std::wstring&& key, std::wstring&& value) : key_(std::move(key)), value_(std::move(value)) {}
        std::wstring const & Key() const { return key_; }
        std::wstring const & Value() const { return value_; }
        FABRIC_FIELDS_02(key_, value_);

    private:
        std::wstring key_;
        std::wstring value_;
    };

    class MessagePropertyUserDefined
    {
    public:
        MessagePropertyUserDefined(const std::wstring& value) : value_(value) 
        {
            thisPtr_ = reinterpret_cast<std::uintptr_t>(this);
            tickCount_ = Stopwatch::Now();
            Trace.WriteNoise(TraceType, "MessagePropertyUserDefined contructed at {0}:{1}", thisPtr_, tickCount_);
        }

        MessagePropertyUserDefined(const MessagePropertyUserDefined& source) : value_(source.value_)
        {
            thisPtr_ = reinterpret_cast<std::uintptr_t>(this);
            tickCount_ = Stopwatch::Now();
            Trace.WriteNoise(TraceType, "MessagePropertyUserDefined copy-contructed at {0}:{1}", thisPtr_, tickCount_);
        }

        ~MessagePropertyUserDefined()
        {
            Trace.WriteNoise(TraceType, "~MessagePropertyUserDefined called on {0}:{1}", thisPtr_, tickCount_); 
        }

        const std::wstring& Value() const { return value_; } 

    private:
        std::wstring value_;

        // The following two fields are used to ID an object for tracing purpose
        std::uintptr_t thisPtr_;
        StopwatchTime tickCount_;
    };

    struct MessageHeadersDeserializationResult
    {
        std::size_t headerNumber = 0;
        std::size_t exampleHeaderNumber = 0;
        std::size_t example2HeaderNumber = 0;
        std::size_t example3HeaderNumber = 0;
        std::size_t bytesDeserialized = 0;
    };

    void AddMessageHeaders(MessageHeaders& messageHeaders, int number)
    {
        Trace.WriteInfo(TraceType, "Adding message headers ...");

        for (std::int32_t i = 0; i < number; i ++)
        {
            switch (i % 3)
            {
            case 0:
                {
                    auto name = std::wstring(L"ExampleHeader");
                    auto samples = std::vector<std::int32_t>();
                    for (std::int32_t j = 0; j < i * 5; j++) { samples.push_back(i); }
                    ExampleHeader header(std::move(name), std::move(samples), i);
                    messageHeaders.Add(header);
                    Trace.WriteInfo(TraceType, "{0}: ExampleHeader added.", i);
                }
                break;

            case 1:
                {
                    auto key = std::wstring(L"ExampleHeader2 Key");
                    auto value = std::wstring(L"ExampleHeader2 Value");
                    ExampleHeader2 header(std::move(key), std::move(value), i);
                    messageHeaders.Add(header);
                    Trace.WriteInfo(TraceType, "{0}: ExampleHeader2 added.", i);
                }
                break;

            case 2:  
                {
                    auto key = std::wstring(L"ExampleHeader3 Key");
                    auto value = std::wstring(L"ExampleHeader3 Value");
                    ExampleHeader3 header(std::move(key), std::move(value), i);
                    messageHeaders.Add(header);
                    Trace.WriteInfo(TraceType, "{0}: ExampleHeader3 added.", i);
                }
                break;
            }
        }
    }

    template <class T> void AddHeader(BiqueWriteStream& biqueStream, T const & header)
    {
        biqueStream << header.Id;

        // Write a placeholder for header size and record its position
        MessageHeaderSize headerSize = 0;
        biqueStream << headerSize;
        ByteBiqueIterator headerSizeCursor = biqueStream.GetCursor() - sizeof(MessageHeaderSize);

        std::size_t beforeSize = biqueStream.Size();

        std::vector<::byte> bytes;

        Serialization::IFabricSerializable * serializable = const_cast<T*>(&header);

        expect(FabricSerializer::Serialize(serializable, bytes).IsSuccess()) << fatal;
        biqueStream.WriteBytes(bytes.data(), bytes.size());

        std::size_t afterSize = biqueStream.Size();

        CODING_ERROR_ASSERT((afterSize - beforeSize) <= std::numeric_limits<MessageHeaderSize>::max());
        headerSize = (MessageHeaderSize)(afterSize - beforeSize);

        // Write actual header size
        biqueStream.SeekTo(headerSizeCursor);
        biqueStream << headerSize; 
        biqueStream.SeekToEnd();
    }

    void AddMessageHeaders(BiqueWriteStream& biqueStream, int number)
    {
        Trace.WriteInfo(TraceType, "Adding message headers ...");

        for (std::int32_t i = 0; i < number; i ++)
        {
            switch (i % 3)
            {
            case 0:
                {
                    auto name = std::wstring(L"ExampleHeader");
                    auto samples = std::vector<std::int32_t>();
                    for (std::int32_t j = 0; j < i * 5; j++) { samples.push_back(i); }
                    ExampleHeader header(std::move(name), std::move(samples), i);
                    AddHeader(biqueStream, header);
                    Trace.WriteInfo(TraceType, "{0}: ExampleHeader added.", i);
                }
                break;

            case 1:
                {
                    auto key = std::wstring(L"ExampleHeader2 Key");
                    auto value = std::wstring(L"ExampleHeader2 Value");
                    ExampleHeader2 header(std::move(key), std::move(value), i);
                    AddHeader(biqueStream, header);
                    Trace.WriteInfo(TraceType, "{0}: ExampleHeader2 added.", i);
                }
                break;

            case 2:  
                {
                    auto key = std::wstring(L"ExampleHeader3 Key");
                    auto value = std::wstring(L"ExampleHeader3 Value");
                    ExampleHeader3 header(std::move(key), std::move(value), i);
                    AddHeader(biqueStream, header);
                    Trace.WriteInfo(TraceType, "{0}: ExampleHeader3 added.", i);
                }
                break;
            }
        }
    }

    MessageHeadersDeserializationResult MessageHeadersIterateAllExplicitly(MessageHeaders& messageHeaders)
    {
        Trace.WriteInfo(TraceType, "Test iterator explicitly ...");
        MessageHeadersDeserializationResult result;
        for(auto header_iter = messageHeaders.Begin(); header_iter != messageHeaders.End(); ++header_iter)
        {
            Trace.WriteInfo(TraceType, "header[{0}] = {1}", result.headerNumber, header_iter->Id());
            ++ result.headerNumber;

            switch (header_iter->Id())
            {
            case MessageHeaderId::Example:
                {
                    ExampleHeader header = header_iter->Deserialize<ExampleHeader>();
                    ++ result.exampleHeaderNumber;
                    result.bytesDeserialized += header_iter->ByteTotalInStream();
                    Trace.WriteInfo(TraceType,
                        "{0}: ExampleHeader: name = {1}, sample size = {2}", 
                        header.Seq(), 
                        header.Name(),
                        header.Samples().size());
                }
                break;

            case MessageHeaderId::Example2:
                {
                    ExampleHeader2 header = header_iter->Deserialize<ExampleHeader2>();
                    ++ result.example2HeaderNumber;
                    result.bytesDeserialized += header_iter->ByteTotalInStream();
                    Trace.WriteInfo(TraceType,
                        "{0}: ExampleHeader2: key = {1}, value = {2}",
                        header.Seq(),
                        header.Key(),
                        header.Value());
                }
                break;

            case MessageHeaderId::Example3:
                {
                    ExampleHeader3 header = header_iter->Deserialize<ExampleHeader3>();
                    ++ result.example3HeaderNumber;
                    result.bytesDeserialized += header_iter->ByteTotalInStream();
                    Trace.WriteInfo(TraceType,
                        "{0}: ExampleHeader3: key = {1}, value = {2}",
                        header.Seq(),
                        header.Key(),
                        header.Value());
                }
                break;
            }
            Trace.WriteNoise(TraceType, "Bytes deserialized: {0}", result.bytesDeserialized);
        }

        return result;
    }

    MessageHeadersDeserializationResult MessageHeadersIterateAllByForEach(MessageHeaders& messageHeaders)
    {
        Trace.WriteInfo(TraceType, "Testing iterator with \"for each\" ...");
        MessageHeadersDeserializationResult result;
        for(MessageHeaders::HeaderReference & headerRef : messageHeaders)
        {
            ++ result.headerNumber;

            switch (headerRef.Id())
            {
            case MessageHeaderId::Example:
                {
                    ExampleHeader header = headerRef.Deserialize<ExampleHeader>();
                    ++ result.exampleHeaderNumber;
                    result.bytesDeserialized += headerRef.ByteTotalInStream();
                    Trace.WriteInfo(TraceType,
                        "{0}: ExampleHeader: name = {1}, sample size = {2}", 
                        header.Seq(), 
                        header.Name(),
                        header.Samples().size());
                }
                break;

            case MessageHeaderId::Example2:
                {
                    ExampleHeader2 header = headerRef.Deserialize<ExampleHeader2>();
                    ++ result.example2HeaderNumber;
                    result.bytesDeserialized += headerRef.ByteTotalInStream();
                    Trace.WriteInfo(TraceType,
                        "{0}: ExampleHeader2: key = {1}, value = {2}",
                        header.Seq(),
                        header.Key(),
                        header.Value());
                }
                break;

            case MessageHeaderId::Example3:
                {
                    ExampleHeader3 header = headerRef.Deserialize<ExampleHeader3>();
                    ++ result.example3HeaderNumber;
                    result.bytesDeserialized += headerRef.ByteTotalInStream();
                    Trace.WriteInfo(TraceType,
                        "{0}: ExampleHeader3: key = {1}, value = {2}",
                        header.Seq(),
                        header.Key(),
                        header.Value());
                }
                break;
            }
            Trace.WriteNoise(TraceType, "Bytes deserialized: {0}", result.bytesDeserialized);
        }

        return result;
    }

    void RemoveHeadersAtOddIndex(MessageHeaders& messageHeaders)
    {
        Trace.WriteInfo(TraceType, "Remove message headers at odd index ...");
        int i = 0;
        for(auto header_iter = messageHeaders.Begin(); header_iter != messageHeaders.End(); )
        {
            if (i % 2 == 1)
            {
                messageHeaders.Remove(header_iter);
            }
            else
            {
                ++header_iter;
            }

            ++i;
        }
    }

    void RemoveHeadersAtEvenIndex(MessageHeaders& messageHeaders)
    {
        Trace.WriteInfo(TraceType, "Remove message headers at even index ...");
        int i = 0;
        for(auto header_iter = messageHeaders.Begin(); header_iter != messageHeaders.End(); )
        {
            if (i % 2 == 0)
            {
                messageHeaders.Remove(header_iter);
            }
            else
            {
                ++header_iter;
            }

            ++i;
        }
    }

    bool TryReadFirstExampleHeader(MessageHeaders& messageHeaders)
    {
        ExampleHeader headerRead;
        if (messageHeaders.TryReadFirst(headerRead))
        {
            Trace.WriteInfo(TraceType,
                "{0}: {1}: ExampleHeader: name = {2}, sample size = {3}", 
                __FUNCTION__,
                headerRead.Seq(), 
                headerRead.Name(),
                headerRead.Samples().size());
            return true;
        }
        else
        {
            Trace.WriteInfo(TraceType, "{0}: could not find ExampleHeader.", __FUNCTION__);
            return false;
        }
    }

    bool TryReadFirstExampleHeader2(MessageHeaders& messageHeaders)
    {
        ExampleHeader2 headerRead;
        if (messageHeaders.TryReadFirst(headerRead))
        {
            Trace.WriteInfo(TraceType,
                "{0}: {1}: header key = {1}, value = {2}", 
                __FUNCTION__,
                headerRead.Seq(),
                headerRead.Key(), 
                headerRead.Value());
            return true;
        }
        else
        {
            Trace.WriteInfo(TraceType, "{0}: could not find ExampleHeader2.", __FUNCTION__);
            return false;
        }
    }

    static void SerializeOnce_SingleThread() // Serialize headers once, copy to messages without buffer merging
    {
        // create a stream object to add all shared headers
        auto sharedStream = KtlFabricSerializer::CreateSerializableStream();

        std::wstring testAction = L"SerializeOnce";
        auto status = MessageHeaders::Serialize(*sharedStream, ActionHeader(testAction));
        expect(status >= 0) << fatal;

        auto testActor = Actor::GenericTestActor;
        status = MessageHeaders::Serialize(*sharedStream, ActorHeader(testActor));
        expect(status >= 0) << fatal;

        ExampleHeader2 eh2(Guid::NewGuid().ToString(), Guid::NewGuid().ToString(), 101);
        status = MessageHeaders::Serialize(*sharedStream, eh2);
        expect(status >= 0) << fatal;

        ExampleHeader3 eh3(
            L"12345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890",
            L"asdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnm",
            202);
        status = MessageHeaders::Serialize(*sharedStream, eh3);
        expect(status >= 0) << fatal;

        // add shared headers to messages
        MessageId relatesTo1;
        auto msg1 = std::make_unique<Message>();
        msg1->Headers.Add(MessageIdHeader()); // non-shared
        msg1->Headers.Add(*sharedStream, true); // shared
        msg1->Headers.Add(RelatesToHeader(relatesTo1)); // no-shared

        expect(msg1->Actor == testActor) << fatal;
        expect(msg1->Action == testAction) << fatal;
        expect(msg1->RelatesTo == relatesTo1) << fatal;

        auto msg2 = std::make_unique<Message>();
        msg2->Headers.Add(MessageIdHeader()); // non-shared
        msg2->Headers.Add(*sharedStream, true);
        MessageId relatesTo2;
        msg2->Headers.Add(RelatesToHeader(relatesTo2)); // no-shared

        expect(msg2->Actor == testActor) << fatal;
        expect(msg2->Action == testAction) << fatal;
        expect(msg2->RelatesTo == relatesTo2) << fatal;

        ExampleHeader2 deh2;
        auto foundExampleHeader2 = msg1->Headers.TryReadFirst(deh2);
        expect(foundExampleHeader2) << fatal;
        expect(deh2.Key() == eh2.Key()) << fatal;
        expect(deh2.Value() == eh2.Value()) << fatal;
        expect(deh2.Seq() == eh2.Seq()) << fatal;

        deh2 = ExampleHeader2();
        foundExampleHeader2 = msg2->Headers.TryReadFirst(deh2);
        expect(foundExampleHeader2) << fatal;
        expect(deh2.Key() == eh2.Key()) << fatal;
        expect(deh2.Value() == eh2.Value()) << fatal;
        expect(deh2.Seq() == eh2.Seq()) << fatal;

        ExampleHeader3 deh3;
        auto foundExampleHeader3 = msg1->Headers.TryReadFirst(deh3);
        expect(foundExampleHeader3) << fatal;
        expect(deh3.Key() == eh3.Key()) << fatal;
        expect(deh3.Value() == eh3.Value()) << fatal;
        expect(deh3.Seq() == eh3.Seq()) << fatal;

        foundExampleHeader3 = msg2->Headers.TryReadFirst(deh3);
        expect(foundExampleHeader3) << fatal;
        expect(deh3.Key() == eh3.Key()) << fatal;
        expect(deh3.Value() == eh3.Value()) << fatal;
        expect(deh3.Seq() == eh3.Seq()) << fatal;

        expect(msg1->MessageId != msg2->MessageId) << fatal;
    }

    static void SerializeOnce_MultiThread() // Serialize headers once, copy to messages without buffer merging
    {
        auto testAction = std::wstring(L"SerializeOnce");
        auto testActor = Actor::GenericTestActor;
        ExampleHeader2 eh2(Guid::NewGuid().ToString(), Guid::NewGuid().ToString(), 101);
        ExampleHeader3 eh3(
            L"12345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890",
            L"asdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnm",
            202);

        // create a stream object to add all shared headers
        auto sharedStream = KtlFabricSerializer::CreateSerializableStream();
        {
            auto status = MessageHeaders::Serialize(*sharedStream, ActionHeader(testAction));
            expect(status >= 0) << fatal;

            status = MessageHeaders::Serialize(*sharedStream, ActorHeader(testActor));
            expect(status >= 0) << fatal;

            status = MessageHeaders::Serialize(*sharedStream, eh2);
            expect(status >= 0) << fatal;

            status = MessageHeaders::Serialize(*sharedStream, eh3);
            expect(status >= 0) << fatal;
        }

        // add shared headers to many messages
        auto completeCount = std::make_shared<atomic_uint64>(0);
        auto allCompleted = std::make_shared<AutoResetEvent>(false);
        const std::size_t threadCount = 12;

        auto messageIdSet = std::make_shared<std::set<MessageId>>();
        auto lock = std::make_shared<RwLock>();

        for (int i = 0; i < threadCount; ++i)
        {
            Threadpool::Post([=, &sharedStream]
            {
                MessageId relatesTo1;
                auto msg1 = std::make_unique<Message>();
                msg1->Headers.Add(MessageIdHeader()); // non-shared
                msg1->Headers.Add(*sharedStream, true); // shared
                msg1->Headers.Add(RelatesToHeader(relatesTo1)); // no-shared

                expect(msg1->Actor == testActor) << fatal;
                expect(msg1->Action == testAction) << fatal;
                expect(msg1->RelatesTo == relatesTo1) << fatal;

                auto msg2 = std::make_unique<Message>();
                msg2->Headers.Add(MessageIdHeader()); // non-shared
                msg2->Headers.Add(*sharedStream, true);
                MessageId relatesTo2;
                msg2->Headers.Add(RelatesToHeader(relatesTo2)); // no-shared

                expect(msg2->Actor == testActor) << fatal;
                expect(msg2->Action == testAction) << fatal;
                expect(msg2->RelatesTo == relatesTo2) << fatal;

                ExampleHeader2 deh2;
                auto foundExampleHeader2 = msg1->Headers.TryReadFirst(deh2);
                expect(foundExampleHeader2) << fatal;
                expect(deh2.Key() == eh2.Key()) << fatal;
                expect(deh2.Value() == eh2.Value()) << fatal;
                expect(deh2.Seq() == eh2.Seq()) << fatal;

                deh2 = ExampleHeader2();
                foundExampleHeader2 = msg2->Headers.TryReadFirst(deh2);
                expect(foundExampleHeader2) << fatal;
                expect(deh2.Key() == eh2.Key()) << fatal;
                expect(deh2.Value() == eh2.Value()) << fatal;
                expect(deh2.Seq() == eh2.Seq()) << fatal;

                ExampleHeader3 deh3;
                auto foundExampleHeader3 = msg1->Headers.TryReadFirst(deh3);
                expect(foundExampleHeader3) << fatal;
                expect(deh3.Key() == eh3.Key()) << fatal;
                expect(deh3.Value() == eh3.Value()) << fatal;
                expect(deh3.Seq() == eh3.Seq()) << fatal;

                foundExampleHeader3 = msg2->Headers.TryReadFirst(deh3);
                expect(foundExampleHeader3) << fatal;
                expect(deh3.Key() == eh3.Key()) << fatal;
                expect(deh3.Value() == eh3.Value()) << fatal;
                expect(deh3.Seq() == eh3.Seq()) << fatal;

                // verify message IDs are all different
                {
                    AcquireWriteLock grab(*lock);

                    expect(messageIdSet->insert(msg1->MessageId).second) << fatal;
                    expect(messageIdSet->insert(msg2->MessageId).second) << fatal;
                }

                if (++(*completeCount) == threadCount)
                {
                    allCompleted->Set();
                }
            });
        }

        expect(allCompleted->WaitOne(TimeSpan::FromSeconds(30))) << fatal;
    }

    static void SerializeOnceWithBufferMerging_SingleThread() // Serialize headers once, merge into a single buffer before copying to many messages
    {
        auto testAction = std::wstring(L"SerializeOnce");
        auto testActor = Actor::GenericTestActor;
        ExampleHeader2 eh2(Guid::NewGuid().ToString(), Guid::NewGuid().ToString(), 101);
        ExampleHeader3 eh3(
            L"12345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890",
            L"asdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnm",
            202);

        // Since shared headers will be added to many messages, so it is worthwhile to merge buffer list in stream 
        // to a single buffer, instead of going through the buffer list everytime when adding them to messages.
        KBuffer::SPtr sharedHeaders;
        {
            // create a stream object to add all shared headers
            auto sharedStream = KtlFabricSerializer::CreateSerializableStream();

            auto status = MessageHeaders::Serialize(*sharedStream, ActionHeader(testAction));
            expect(status >= 0) << fatal;

            status = MessageHeaders::Serialize(*sharedStream, ActorHeader(testActor));
            expect(status >= 0) << fatal;

            status = MessageHeaders::Serialize(*sharedStream, eh2);
            expect(status >= 0) << fatal;

            status = MessageHeaders::Serialize(*sharedStream, eh3);
            expect(status >= 0) << fatal;

            status = KtlFabricSerializer::CreateKBufferFromStream(*sharedStream, sharedHeaders);
            expect(status >= 0) << fatal;
        }

        // add shared headers to many messages
        std::set<MessageId> messageIdSet;
        for (int i = 0; i < 64; ++i)
        {
            MessageId relatesTo;
            auto msg = std::make_unique<Message>();
            msg->Headers.Add(MessageIdHeader()); // non-shared
            msg->Headers.Add(*sharedHeaders, true); // shared
            msg->Headers.Add(RelatesToHeader(relatesTo)); // no-shared

            expect(msg->Actor == testActor) << fatal;
            expect(msg->Action == testAction) << fatal;
            expect(msg->RelatesTo == relatesTo) << fatal;

            ExampleHeader2 deh2;
            auto foundExampleHeader2 = msg->Headers.TryReadFirst(deh2);
            expect(foundExampleHeader2) << fatal;
            expect(deh2.Key() == eh2.Key()) << fatal;
            expect(deh2.Value() == eh2.Value()) << fatal;
            expect(deh2.Seq() == eh2.Seq()) << fatal;

            ExampleHeader3 deh3;
            auto foundExampleHeader3 = msg->Headers.TryReadFirst(deh3);
            expect(foundExampleHeader3) << fatal;
            expect(deh3.Key() == eh3.Key()) << fatal;
            expect(deh3.Value() == eh3.Value()) << fatal;
            expect(deh3.Seq() == eh3.Seq()) << fatal;

            // verify message IDs are all different
            expect(messageIdSet.insert(msg->MessageId).second) << fatal;
        }
    }

    static void SerializeOnceWithBufferMerging_MultiThread() // Serialize headers once, merge into a single buffer before copying to many messages
    {
        auto testAction = std::wstring(L"SerializeOnce");
        auto testActor = Actor::GenericTestActor;
        ExampleHeader2 eh2(Guid::NewGuid().ToString(), Guid::NewGuid().ToString(), 101);
        ExampleHeader3 eh3(
            L"12345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890",
            L"asdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnmasdfghjklqwertyuiopzxcvbnm",
            202);

        // Since shared headers will be added to many messages, so it is worthwhile to merge buffer list in stream 
        // to a single buffer, instead of going through the buffer list everytime when adding them to messages.
        KBuffer::SPtr sharedHeaders;
        {
            // create a stream object to add all shared headers
            auto sharedStream = KtlFabricSerializer::CreateSerializableStream();

            auto status = MessageHeaders::Serialize(*sharedStream, ActionHeader(testAction));
            expect(status >= 0) << fatal;

            status = MessageHeaders::Serialize(*sharedStream, ActorHeader(testActor));
            expect(status >= 0) << fatal;

            status = MessageHeaders::Serialize(*sharedStream, eh2);
            expect(status >= 0) << fatal;

            status = MessageHeaders::Serialize(*sharedStream, eh3);
            expect(status >= 0) << fatal;

            status = KtlFabricSerializer::CreateKBufferFromStream(*sharedStream, sharedHeaders);
            expect(status >= 0) << fatal;
        }

        // add shared headers to many messages
        auto completeCount = std::make_shared<atomic_uint64>(0);
        auto allCompleted = std::make_shared<AutoResetEvent>(false);
        const std::size_t threadCount = 64;

        auto messageIdSet = std::make_shared<std::set<MessageId>>();
        auto lock = std::make_shared<RwLock>();

        for (int i = 0; i < threadCount; ++i)
        {
            Threadpool::Post([=]
            {
                MessageId relatesTo1;
                auto msg1 = std::make_unique<Message>();
                msg1->Headers.Add(MessageIdHeader()); // non-shared
                msg1->Headers.Add(*sharedHeaders, true); // shared
                msg1->Headers.Add(RelatesToHeader(relatesTo1)); // no-shared

                expect(msg1->Actor == testActor) << fatal;
                expect(msg1->Action == testAction) << fatal;
                expect(msg1->RelatesTo == relatesTo1) << fatal;

                auto msg2 = std::make_unique<Message>();
                msg2->Headers.Add(MessageIdHeader()); // non-shared
                msg2->Headers.Add(*sharedHeaders, true);
                MessageId relatesTo2;
                msg2->Headers.Add(RelatesToHeader(relatesTo2)); // no-shared

                expect(msg2->Actor == testActor) << fatal;
                expect(msg2->Action == testAction) << fatal;
                expect(msg2->RelatesTo == relatesTo2) << fatal;

                ExampleHeader2 deh2;
                auto foundExampleHeader2 = msg1->Headers.TryReadFirst(deh2);
                expect(foundExampleHeader2) << fatal;
                expect(deh2.Key() == eh2.Key()) << fatal;
                expect(deh2.Value() == eh2.Value()) << fatal;
                expect(deh2.Seq() == eh2.Seq()) << fatal;

                deh2 = ExampleHeader2();
                foundExampleHeader2 = msg2->Headers.TryReadFirst(deh2);
                expect(foundExampleHeader2) << fatal;
                expect(deh2.Key() == eh2.Key()) << fatal;
                expect(deh2.Value() == eh2.Value()) << fatal;
                expect(deh2.Seq() == eh2.Seq()) << fatal;

                ExampleHeader3 deh3;
                auto foundExampleHeader3 = msg1->Headers.TryReadFirst(deh3);
                expect(foundExampleHeader3) << fatal;
                expect(deh3.Key() == eh3.Key()) << fatal;
                expect(deh3.Value() == eh3.Value()) << fatal;
                expect(deh3.Seq() == eh3.Seq()) << fatal;

                foundExampleHeader3 = msg2->Headers.TryReadFirst(deh3);
                expect(foundExampleHeader3) << fatal;
                expect(deh3.Key() == eh3.Key()) << fatal;
                expect(deh3.Value() == eh3.Value()) << fatal;
                expect(deh3.Seq() == eh3.Seq()) << fatal;

                // verify message IDs are all different
                {
                    AcquireWriteLock grab(*lock);

                    expect(messageIdSet->insert(msg1->MessageId).second) << fatal;
                    expect(messageIdSet->insert(msg2->MessageId).second) << fatal;
                }

                if (++(*completeCount) == threadCount)
                {
                    allCompleted->Set();
                }
            });
        }

        expect(allCompleted->WaitOne(TimeSpan::FromSeconds(30))) << fatal;
    }

    static void SerializeOnce_NoCopy_SingleThread() // Serialize headers once, no memory copy for sharing headers
    {
        MessageBodyExample messageBody(std::wstring(L"example message body key"), std::wstring(L"example message body value"));
        auto msg1 = std::make_unique<Message>(messageBody);
        auto msg2 = std::make_unique<Message>(messageBody);

        auto testAction = std::wstring(L"SerializeOnce_NoCopy");
        auto testActor = Actor::GenericTestActor;
        MessageId relatesTo1;
        MessageId relatesTo2;

        {
            // scope the following to show that the lifetime of "sharedBuffers"
            // below does not have to be the same as the messages that use it.

            // create a stream object to add all shared headers
            auto sharedStream = KtlFabricSerializer::CreateSerializableStream();

            auto status = MessageHeaders::Serialize(*sharedStream, ActionHeader(testAction));
            expect(status >= 0) << fatal;

            status = MessageHeaders::Serialize(*sharedStream, ActorHeader(testActor));
            expect(status >= 0) << fatal;

            ByteBique sharedBuffers;
            MessageHeaders::MakeSharedBuffers(*sharedStream, sharedBuffers);

            msg1->Headers.Add(MessageIdHeader()); // non-shared
            msg1->Headers.SetShared(sharedBuffers, true); //shared
            msg1->Headers.Add(RelatesToHeader(relatesTo1)); // no-shared

            msg2->Headers.Add(MessageIdHeader()); // non-shared
            msg2->Headers.SetShared(sharedBuffers, true); // shared
            msg2->Headers.Add(RelatesToHeader(relatesTo2)); // no-shared
        }

        expect(msg1->Actor == testActor) << fatal;
        expect(msg1->Action == testAction) << fatal;
        expect(msg1->RelatesTo == relatesTo1) << fatal;

        expect(msg2->Actor == testActor) << fatal;
        expect(msg2->Action == testAction) << fatal;
        expect(msg2->RelatesTo == relatesTo2) << fatal;

        expect(msg1->MessageId != msg2->MessageId) << fatal;

        MessageBodyExample messageDeserialized1;
        expect(msg1->GetBody(messageDeserialized1)) << fatal;
        expect(messageDeserialized1.Key() == messageBody.Key()) << fatal;
        expect(messageDeserialized1.Value() == messageBody.Value()) << fatal;

        MessageBodyExample messageDeserialized2;
        expect(msg1->GetBody(messageDeserialized2)) << fatal;
        expect(messageDeserialized2.Key() == messageBody.Key()) << fatal;
        expect(messageDeserialized2.Value() == messageBody.Value()) << fatal;
    }

    static void SerializeOnce_NoCopy_MultipleThread() // Serialize headers once, no memory copy for sharing headers
    {
        auto testAction = std::wstring(L"SerializeOnce_NoCopy");
        auto testActor = Actor::GenericTestActor;

        auto completeCount = std::make_shared<atomic_uint64>(0);
        auto allCompleted = std::make_shared<AutoResetEvent>(false);
        const std::size_t threadCount = 64;

        auto messageIdSet = std::make_shared<std::set<MessageId>>();
        auto lock = std::make_shared<RwLock>();

        auto msg = std::make_unique<Message>();

        {
            // scope the following to show that the lifetime of "sharedBuffers"
            // below does not have to be the same as the messages that use it.

            // create a stream object to add all shared headers
            auto sharedStream = KtlFabricSerializer::CreateSerializableStream();

            auto status = MessageHeaders::Serialize(*sharedStream, ActionHeader(testAction));
            expect(status >= 0) << fatal;

            status = MessageHeaders::Serialize(*sharedStream, ActorHeader(testActor));
            expect(status >= 0) << fatal;

            ByteBique sharedBuffers;
            MessageHeaders::MakeSharedBuffers(*sharedStream, sharedBuffers);

            // add sharedBuffers to keep it alive when leaving this scope
            msg->Headers.Add(MessageIdHeader()); // non-shared
            msg->Headers.SetShared(sharedBuffers, true); //shared

            for (unsigned int i = 0; i < threadCount; ++i)
            {
                Threadpool::Post([=, &sharedBuffers]
                {
                    MessageBodyExample messageBody(std::wstring(L"example message body key"), std::wstring(L"example message body value"));

                    auto msg1 = std::make_unique<Message>(messageBody);
                    msg1->Headers.Add(MessageIdHeader()); // non-shared
                    msg1->Headers.SetShared(sharedBuffers, true); //shared
                    MessageId relatesTo1;
                    msg1->Headers.Add(RelatesToHeader(relatesTo1)); // no-shared

                    auto msg2 = std::make_unique<Message>(messageBody);
                    msg2->Headers.Add(MessageIdHeader()); // non-shared
                    msg2->Headers.SetShared(sharedBuffers, true); // shared
                    MessageId relatesTo2;
                    msg2->Headers.Add(RelatesToHeader(relatesTo2)); // no-shared

                    expect(msg1->Actor == testActor) << fatal;
                    expect(msg1->Action == testAction) << fatal;
                    expect(msg1->RelatesTo == relatesTo1) << fatal;

                    expect(msg2->Actor == testActor) << fatal;
                    expect(msg2->Action == testAction) << fatal;
                    expect(msg2->RelatesTo == relatesTo2) << fatal;

                    MessageBodyExample messageDeserialized1;
                    expect(msg1->GetBody(messageDeserialized1)) << fatal;
                    expect(messageDeserialized1.Key() == messageBody.Key()) << fatal;
                    expect(messageDeserialized1.Value() == messageBody.Value()) << fatal;

                    MessageBodyExample messageDeserialized2;
                    expect(msg1->GetBody(messageDeserialized2)) << fatal;
                    expect(messageDeserialized2.Key() == messageBody.Key()) << fatal;
                    expect(messageDeserialized2.Value() == messageBody.Value()) << fatal;

                    // verify message IDs are all different
                    {
                        AcquireWriteLock grab(*lock);

                        expect(messageIdSet->insert(msg1->MessageId).second) << fatal;
                        expect(messageIdSet->insert(msg2->MessageId).second) << fatal;
                    }

                    if (++(*completeCount) == threadCount)
                    {
                        allCompleted->Set();
                    }
                });
            }
        }

        expect(allCompleted->WaitOne(TimeSpan::FromSeconds(30))) << fatal;
    }

    static void TestSimpleExampleHeader()
    {
        auto name = std::wstring(L"SamplesName");
        auto samples = std::vector<std::int32_t>();
        for (std::int32_t i=0; i<10; i++) { samples.push_back(i); }

        ExampleHeader header(std::move(name), std::move(samples));
        std::vector<::byte> buffer;

        expect(FabricSerializer::Serialize(&header, buffer).IsSuccess()) << fatal;

        ExampleHeader header2;

        expect(FabricSerializer::Deserialize(header2, buffer).IsSuccess()) << fatal;

        expect(header.Name() == header2.Name()) << fatal;
        expect(header.Samples() == header2.Samples()) << fatal;
    }

    void TestRemoveAll(MessageHeaders & messageHeaders)
    {
        messageHeaders.RemoveAll();

        int headerCount = 0;
        for(auto iter = messageHeaders.Begin(); iter != messageHeaders.End(); ++iter)
        {
            ++headerCount;
        }

        expect(headerCount == 0) << fatal;

        expect(messageHeaders.Action == std::wstring()) << fatal;
        expect(messageHeaders.Actor == Actor::Enum::Empty) << fatal;
        expect(messageHeaders.MessageId == MessageId(Common::Guid::Empty(), 0)) << fatal;
        expect(messageHeaders.RelatesTo == MessageId(Common::Guid::Empty(), 0)) << fatal;
        expect(messageHeaders.RetryCount == 0) << fatal;
        expect(messageHeaders.FaultErrorCodeValue == Common::ErrorCodeValue::Success) << fatal;
        expect(!(messageHeaders.ExpectsReply)) << fatal;
        expect(!(messageHeaders.Idempotent)) << fatal;
        expect(!(messageHeaders.HighPriority)) << fatal;
        expect(!(messageHeaders.HasFaultBody)) << fatal;
        expect(!(messageHeaders.IsUncorrelatedReply)) << fatal;
    }

    static void EnumerateAllHeaderOfSimpleType()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        MessageHeaders messageHeaders;
        AddMessageHeaders(messageHeaders, 10);

        auto result = MessageHeadersIterateAllExplicitly(messageHeaders);
        expect(result.headerNumber == 10) << fatal;
        expect(result.exampleHeaderNumber == 4) << fatal;
        expect(result.example2HeaderNumber == 3) << fatal;
        expect(result.example3HeaderNumber == 3) << fatal;

        result = MessageHeadersIterateAllByForEach(messageHeaders);
        expect(result.headerNumber == 10) << fatal;
        expect(result.exampleHeaderNumber == 4) << fatal;
        expect(result.example2HeaderNumber == 3) << fatal;
        expect(result.example3HeaderNumber == 3) << fatal;

        RemoveHeadersAtOddIndex(messageHeaders);

        result = MessageHeadersIterateAllExplicitly(messageHeaders);
        expect(result.headerNumber == 5) << fatal;
        expect(result.exampleHeaderNumber == 2) << fatal;
        expect(result.example2HeaderNumber == 1) << fatal;
        expect(result.example3HeaderNumber == 2) << fatal;

        result = MessageHeadersIterateAllByForEach(messageHeaders);
        expect(result.headerNumber == 5) << fatal;
        expect(result.exampleHeaderNumber == 2) << fatal;
        expect(result.example2HeaderNumber == 1) << fatal;
        expect(result.example3HeaderNumber == 2) << fatal;

        MessageHeaders anotherMessageHeaders;
        AddMessageHeaders(anotherMessageHeaders, 3);
        messageHeaders.AppendFrom(anotherMessageHeaders);

        result = MessageHeadersIterateAllExplicitly(messageHeaders);
        expect(result.headerNumber == 8) << fatal;
        expect(result.exampleHeaderNumber == 3) << fatal;
        expect(result.example2HeaderNumber == 2) << fatal;
        expect(result.example3HeaderNumber == 3) << fatal;
        Trace.WriteInfo(TraceType, "{0}", result.bytesDeserialized);

        result = MessageHeadersIterateAllByForEach(messageHeaders);
        expect(result.headerNumber == 8) << fatal;
        expect(result.exampleHeaderNumber == 3) << fatal;
        expect(result.example2HeaderNumber == 2) << fatal;
        expect(result.example3HeaderNumber == 3) << fatal;

        RemoveHeadersAtEvenIndex(messageHeaders);
        result = MessageHeadersIterateAllExplicitly(messageHeaders);
        expect(result.headerNumber == 4) << fatal;
        expect(result.exampleHeaderNumber == 2) << fatal;
        expect(result.example2HeaderNumber == 0) << fatal;
        expect(result.example3HeaderNumber == 2) << fatal;
        Trace.WriteInfo(TraceType, "{0}", result.bytesDeserialized);

        result = MessageHeadersIterateAllByForEach(messageHeaders);
        expect(result.headerNumber == 4) << fatal;
        expect(result.exampleHeaderNumber == 2) << fatal;
        expect(result.example2HeaderNumber == 0) << fatal;
        expect(result.example3HeaderNumber == 2) << fatal;

        TestRemoveAll(messageHeaders);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void RequestInstanceAndIpcHeaderRoundTrip()
    {
        Message message;
        constexpr std::int64_t instance = 0x100000005LL;
        constexpr std::uint32_t process = 0x80000007u;
        MessageId const id(Guid::NewGuid(), 0xffffffffu);
        expect(message.Headers.Add(RequestInstanceHeader(instance)) == FabricSerializationStatus::Success) << fatal;
        expect(message.Headers.Add(IpcHeader(L"worker", process)) == FabricSerializationStatus::Success) << fatal;
        expect(message.Headers.Add(MessageIdHeader(id)) == FabricSerializationStatus::Success) << fatal;

        RequestInstanceHeader request;
        IpcHeader ipc;
        MessageIdHeader identifier;
        expect(message.Headers.TryReadFirst(identifier)) << fatal;
        expect(identifier.MessageId == id);
        expect(message.Headers.TryReadFirst(ipc)) << fatal;
        expect(message.Headers.TryReadFirst(request)) << fatal;
        expect(request.Instance == instance);
        expect(ipc.From == L"worker");
        expect(ipc.FromProcessId == process);
    }

    static void ActivityAndTimeoutFromMessage()
    {
        Message message;
        ActivityId const activity(ActivityId(Guid::NewGuid()), 0x100000005ULL);
        auto timeout = TimeSpan::FromSeconds(30);
        expect(FabricSerializationStatus::Success == message.Headers.Add(FabricActivityHeader(activity))) << fatal;
        expect(FabricSerializationStatus::Success == message.Headers.Add(TimeoutHeader(timeout))) << fatal;

        expect(FabricActivityHeader::FromMessage(message).ActivityId == activity) << fatal;
        expect(TimeoutHeader::FromMessage(message).GetRemainingTime() == timeout) << fatal;
    }

    static void CommonHeaders()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::wstring action(L"MyAction");
        Actor::Enum actor = Actor::Enum::GenericTestActor;
        MessageId messageId(Common::Guid::NewGuid(), 5);
        Message message;
        MessageHeaders& headers = message.Headers;
        bool expectsReply = true;

        headers.Add(ActionHeader(action));
        headers.Add(ActorHeader(actor));
        headers.Add(MessageIdHeader(messageId));
        headers.Add(RelatesToHeader(messageId));
        headers.Add(ExpectsReplyHeader(expectsReply));
        Trace.WriteInfo(TraceType, "{0}", headers);
        Trace.WriteInfo(TraceType, "{0}", message);

        expect(headers.Action == action) << fatal;
        expect(headers.Actor == actor) << fatal;
        expect(headers.MessageId.Guid.Equals(messageId.Guid)) << fatal;
        expect(headers.MessageId.Index == messageId.Index) << fatal;
        expect(headers.ExpectsReply == expectsReply) << fatal;

        bool gotAction = false;
        bool gotMessageId = false;
        bool gotRelatesTo = false;
        bool gotExpectsReply = false;

        for(auto headerRef : headers)
        {
            switch (headerRef.Id())
            {
            case MessageHeaderId::Action:
                {
                    ActionHeader header = headerRef.Deserialize<ActionHeader>();
                    expect(header.Action == action) << fatal;
                    gotAction = true;
                    break;
                }

            case MessageHeaderId::MessageId:
                {
                    MessageIdHeader header = headerRef.Deserialize<MessageIdHeader>();
                    expect(header.MessageId.Guid.Equals(messageId.Guid)) << fatal;
                    expect(header.MessageId.Index == messageId.Index) << fatal;
                    gotMessageId = true;
                    break;
                }

            case MessageHeaderId::RelatesTo:
                {
                    RelatesToHeader header = headerRef.Deserialize<RelatesToHeader>();
                    expect(header.MessageId.Guid.Equals(messageId.Guid)) << fatal;
                    expect(header.MessageId.Index == messageId.Index) << fatal;
                    gotRelatesTo = true;
                    break;
                }

            case MessageHeaderId::ExpectsReply:
                {
                    ExpectsReplyHeader header = headerRef.Deserialize<ExpectsReplyHeader>();
                    expect(header.ExpectsReply) << fatal;
                    gotExpectsReply = true;
                    break;
                }
            }
        }

        expect(gotAction) << fatal;
        expect(gotMessageId) << fatal;
        expect(gotRelatesTo) << fatal;
        expect(gotExpectsReply) << fatal;

        // Simulate incoming message headers
        ByteBique byteBique;
        BiqueWriteStream biqueStream(byteBique);
        AddHeader(biqueStream, ActionHeader(action));
        AddHeader(biqueStream, ActorHeader(actor));
        AddHeader(biqueStream, MessageIdHeader(messageId));
        AddHeader(biqueStream, RelatesToHeader(messageId));
        AddHeader(biqueStream, ExpectsReplyHeader(expectsReply));

        MessageHeaders incomingHeaders(std::move(ByteBiqueRange(std::move(byteBique))), MessageHeaders::NullReceiveTime());
        expect(incomingHeaders.Action == action) << fatal;
        expect(incomingHeaders.Actor == actor) << fatal;
        expect(incomingHeaders.MessageId.Guid.Equals(messageId.Guid)) << fatal;
        expect(incomingHeaders.MessageId.Index == messageId.Index) << fatal;
        expect(incomingHeaders.ExpectsReply == expectsReply) << fatal;

        TestRemoveAll(headers);
        TestRemoveAll(incomingHeaders);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void MessageProperty()
    {
        Message message;

        // Add an interger
        int testInteger = 12345;
        message.AddProperty(testInteger);

        // Add a wstring
        std::wstring testString = L"test string";
        message.AddProperty(testString);

        // Add a user defined type
        MessagePropertyUserDefined testClass(L"User defined message property");
        message.AddProperty(testClass);

        // Add a user defined type with a user specified name
        const char* propertyName = "User specified name for user defined message property";
        MessagePropertyUserDefined testClass2(L"User defined message property with name");
        message.AddProperty(testClass2, propertyName);

        // Retrieving properties
        int integerRetrieved = message.GetProperty<int>();
        expect(integerRetrieved == testInteger) << fatal;
        std::wstring stringRetrived = message.GetProperty<std::wstring>();
        expect(stringRetrived == testString) << fatal;
        MessagePropertyUserDefined userDefinedPropertyRetrieved = message.GetProperty<MessagePropertyUserDefined>();
        expect(userDefinedPropertyRetrieved.Value() == testClass.Value()) << fatal;
        userDefinedPropertyRetrieved = message.GetProperty<MessagePropertyUserDefined>(propertyName);
        expect(userDefinedPropertyRetrieved.Value() == testClass2.Value()) << fatal;

        // Remove the unamed user defined type
        bool removed = message.RemoveProperty<MessagePropertyUserDefined>();
        expect(removed) << fatal;
        removed = message.RemoveProperty<MessagePropertyUserDefined>();
        expect(!(removed)) << fatal;

        // Add the user defined type with unqiue_ptr
        std::wstring uniquePtrpropertyValue = L"User defined message property with unique pointer";
        std::unique_ptr<MessagePropertyUserDefined> uniquePtr(new MessagePropertyUserDefined(uniquePtrpropertyValue));
        message.AddProperty(std::move(uniquePtr));
        expect(!(uniquePtr)) << fatal;

        // Add the user defined type with shared_ptr
        const char* propertyKey = "Property name for user defined message property with shared pointer";
        std::wstring sharedPtrPropertyValue = L"User defined message property with shared pointer";
        std::shared_ptr<MessagePropertyUserDefined> sharedPtr(new MessagePropertyUserDefined(sharedPtrPropertyValue));
        message.AddProperty(sharedPtr, propertyKey);
        expect(sharedPtr) << fatal;
        sharedPtr.reset();

        // Retrieving properties
        MessagePropertyUserDefined* retrievedPointer = message.TryGetProperty<MessagePropertyUserDefined>();
        expect(retrievedPointer != nullptr) << fatal;
        #pragma warning(suppress : 6011) // there is assert above
        expect(retrievedPointer->Value() == uniquePtrpropertyValue) << fatal;
        userDefinedPropertyRetrieved = message.GetProperty<MessagePropertyUserDefined>();
        expect(userDefinedPropertyRetrieved.Value() == uniquePtrpropertyValue) << fatal;
        retrievedPointer = message.TryGetProperty<MessagePropertyUserDefined>(propertyKey);
        expect(retrievedPointer != nullptr) << fatal;
        expect(retrievedPointer->Value() == sharedPtrPropertyValue) << fatal;
        userDefinedPropertyRetrieved = message.GetProperty<MessagePropertyUserDefined>(propertyKey);
        expect(userDefinedPropertyRetrieved.Value() == sharedPtrPropertyValue) << fatal;
    }

    static void SimpleMessage()
    {
        //
        // Test message headers has both incoming message headers and locally added headers
        //
        {
            ByteBique incomingHeaderBytes;
            BiqueWriteStream biqueStream(incomingHeaderBytes);
            AddMessageHeaders(biqueStream, 2);
            ByteBique emptyBody;

            Message message(
                std::move(ByteBiqueRange(std::move(incomingHeaderBytes))), 
                std::move(ByteBiqueRange(std::move(emptyBody))),
                Message::NullReceiveTime());

            MessageHeaders& headers = message.Headers;
            AddMessageHeaders(headers, 3);

            auto result = MessageHeadersIterateAllExplicitly(headers);
            expect(result.headerNumber == 5) << fatal;
            expect(result.exampleHeaderNumber == 2) << fatal;
            expect(result.example2HeaderNumber == 2) << fatal;
            expect(result.example3HeaderNumber == 1) << fatal;

            RemoveHeadersAtOddIndex(headers);
            result = MessageHeadersIterateAllExplicitly(headers);
            expect(result.headerNumber == 3) << fatal;
            expect(result.exampleHeaderNumber == 2) << fatal;
            expect(result.example2HeaderNumber == 0) << fatal;
            expect(result.example3HeaderNumber == 1) << fatal;

            RemoveHeadersAtEvenIndex(headers);
            result = MessageHeadersIterateAllExplicitly(headers);
            expect(result.headerNumber == 1) << fatal;
            expect(result.exampleHeaderNumber == 1) << fatal;
            expect(result.example2HeaderNumber == 0) << fatal;
            expect(result.example3HeaderNumber == 0) << fatal;

            RemoveHeadersAtEvenIndex(headers);
            result = MessageHeadersIterateAllExplicitly(headers);
            expect(result.headerNumber == 0) << fatal;
            expect(result.exampleHeaderNumber == 0) << fatal;
            expect(result.example2HeaderNumber == 0) << fatal;
            expect(result.example3HeaderNumber == 0) << fatal;
            expect(result.bytesDeserialized == 0) << fatal;
        } 

        //
        // Test message header and body
        //
        {
            // test outgoing message
            MessageBodyExample messageBodyExample(std::wstring(L"example message body key"), std::wstring(L"example message body value"));
            Message message(messageBodyExample);
            expect(message.SerializedHeaderSize() == 0) << fatal;
            expect(message.SerializedBodySize() == 116) << fatal;

            MessageBodyExample messageDeserialized;
            expect(message.GetBody(messageDeserialized)) << fatal;
            expect(messageDeserialized.Key() == messageBodyExample.Key()) << fatal;
            expect(messageDeserialized.Value() == messageBodyExample.Value()) << fatal;
            expect(message.SerializedHeaderSize() == 0) << fatal;
            expect(message.SerializedBodySize() == 116) << fatal;

            // test incoming message
            ByteBique headerBytes;
            BiqueWriteStream headerStream(headerBytes);
            AddMessageHeaders(headerStream, 2);

            ByteBique bodyBytes;
            BiqueWriteStream bodyStream(bodyBytes);

            std::vector<::byte> messageBytes;
            expect(FabricSerializer::Serialize(&messageBodyExample, messageBytes).IsSuccess()) << fatal;
            bodyStream.WriteBytes(messageBytes.data(), messageBytes.size());

            Message incomingMessage(
                std::move(ByteBiqueRange(std::move(headerBytes))),
                std::move(ByteBiqueRange(std::move(bodyBytes))),
                Message::NullReceiveTime());

            MessageBodyExample deserializedFromChunks;
            expect(incomingMessage.GetBody(deserializedFromChunks)) << fatal;
            expect(deserializedFromChunks.Key() == messageBodyExample.Key()) << fatal;
            expect(deserializedFromChunks.Value() == messageBodyExample.Value()) << fatal;
        }
    }

    static void DeepCopyIncomingMessage()
    {
        ByteBique headerBytes;
        BiqueWriteStream headerStream(headerBytes);
        AddMessageHeaders(headerStream, 2);

        MessageBodyExample msgBody(std::wstring(L"example message body key"), std::wstring(L"example message body value"));
        ByteBique bodyBytes;
        BiqueWriteStream bodyStream(bodyBytes);

        std::vector<::byte> messageBytes;
        expect(FabricSerializer::Serialize(&msgBody, messageBytes).IsSuccess()) << fatal;
        bodyStream.WriteBytes(messageBytes.data(), messageBytes.size());

        auto msg = std::make_unique<Message>(msgBody);

        MessageId msgId;
        msg->Headers.Add(MessageIdHeader(msgId));

        std::wstring action = Guid::NewGuid().ToString();
        msg->Headers.Add(ActionHeader(action));

        Message deepCopy = *msg;

        // destroy the original message
        msg.reset();

        expect(deepCopy.MessageId == msgId) << fatal;
        expect(deepCopy.Action == action) << fatal;

        MessageBodyExample bodyInDeepCopy;
        expect(deepCopy.GetBody(bodyInDeepCopy)) << fatal;
        expect(bodyInDeepCopy.Key() == msgBody.Key()) << fatal;
        expect(bodyInDeepCopy.Value() == msgBody.Value()) << fatal;
    }

    static void DeepCopyOutgoingMessage()
    {
        MessageBodyExample msgBody(std::wstring(L"example message body key"), std::wstring(L"example message body value"));
        auto msg = std::make_unique<Message>(msgBody);

        MessageId msgId;
        msg->Headers.Add(MessageIdHeader(msgId));

        std::wstring action = Guid::NewGuid().ToString();
        msg->Headers.Add(ActionHeader(action));

        Message deepCopy(*msg);

        // destroy the original message
        msg.reset();

        expect(deepCopy.MessageId == msgId) << fatal;
        expect(deepCopy.Action == action) << fatal;

        MessageBodyExample bodyInDeepCopy;
        expect(deepCopy.GetBody(bodyInDeepCopy)) << fatal;
        expect(bodyInDeepCopy.Key() == msgBody.Key()) << fatal;
        expect(bodyInDeepCopy.Value() == msgBody.Value()) << fatal;
    }

    static void MessageHeadersTryReadFirstTest()
    {
        // simulate incoming message headers
        ByteBique byteBique;
        BiqueWriteStream biqueStream(byteBique);
        AddMessageHeaders(biqueStream, 2);
        MessageHeaders incomingHeaders(std::move(ByteBiqueRange(std::move(byteBique))), MessageHeaders::NullReceiveTime());
        AddMessageHeaders(incomingHeaders, 1);

        bool found = TryReadFirstExampleHeader(incomingHeaders);
        expect(found) << fatal;
        found = TryReadFirstExampleHeader2(incomingHeaders);
        expect(found) << fatal;
        found = TryReadFirstExampleHeader(incomingHeaders);
        expect(found) << fatal;
    }

    void TestBiqueChunIterator(std::size_t size1, std::size_t size2)
    {
        ByteBique b1;
        for (std::size_t i = 0; i < size1; ++ i)
        {
            b1.push_back('0');
        }

        ByteBique b2;
        for (std::size_t i = 0; i < size2; ++ i)
        {
            b2.push_back('0');
        }

        ByteBiqueRange br1(std::move(b1));
        ByteBiqueRange br2(std::move(b2));

        auto end = BiqueChunkIterator::End(br1, br2);
        std::size_t total = 0;
        for(auto iter = BiqueChunkIterator(br1, br2); iter != end; ++ iter)
        {
            total += iter->size();
        }
        
        expect(total == (size1 + size2)) << fatal;
    }

    static void BiqueChunkIteratorTest()
    {
        TestBiqueChunIterator(36, 36); // 0 == 36 % 3
        TestBiqueChunIterator(37, 37); // 1 == 37 % 3
        TestBiqueChunIterator(38, 38); // 2 == 38 % 3
        TestBiqueChunIterator(36, 38);
        TestBiqueChunIterator(38, 36);
        TestBiqueChunIterator(37, 38);
        TestBiqueChunIterator(38, 37);
        TestBiqueChunIterator(37, 36);
        TestBiqueChunIterator(36, 37);
    }


    static void MessageHeadersAppendFromTest()
    {
        ByteBique byteBique;
        BiqueWriteStream biqueStream(byteBique);
        AddMessageHeaders(biqueStream, 4);
        MessageHeaders headers(std::move(ByteBiqueRange(std::move(byteBique))), MessageHeaders::NullReceiveTime());
        AddMessageHeaders(headers, 2);

        MessageHeaders from;
        AddMessageHeaders(from, 5);

        headers.AppendFrom(from);
        auto result = MessageHeadersIterateAllExplicitly(headers);

        expect(result.headerNumber == 11) << fatal;
        expect(result.exampleHeaderNumber == 5) << fatal;
        expect(result.example2HeaderNumber == 4) << fatal;
        expect(result.example3HeaderNumber == 2) << fatal;

        result = MessageHeadersIterateAllExplicitly(from);
        expect(from.SerializedSize() == 0) << fatal;
        expect(result.bytesDeserialized == 0) << fatal;
        expect(result.headerNumber == 0) << fatal;
    }

    static void CloneTest_SharedHeaderNoCopy()
    {
        auto msg = std::make_unique<Message>();
        msg->Headers.Add(ActionHeader(L"TestAction"));

        // Enables sharing of ActionHeader added above, without CheckPoint(), copy will happen
        msg->CheckPoint();

        // Add separate MessageIdHeader to each clone
        auto clone1 = msg->Clone();
        clone1->Headers.Add(MessageIdHeader());

        auto clone2 = msg->Clone();
        clone2->Headers.Add(MessageIdHeader());

        expect(msg->Action == clone1->Action) << fatal;
        expect(msg->Action == clone2->Action) << fatal;
        expect(msg->MessageId != clone1->MessageId) << fatal;
        expect(msg->MessageId != clone2->MessageId) << fatal;
        expect(clone1->MessageId != clone2->MessageId) << fatal;
    }

    static void TestCloneWithoutExtraHeaders()
    {
        ByteBique headerBytes;
        BiqueWriteStream headerStream(headerBytes);
        AddMessageHeaders(headerStream, 5);

        MessageBodyExample messageBodyExample(std::wstring(L"example message body key"), std::wstring(L"example message body value"));
        ByteBique bodyBytes;
        BiqueWriteStream bodyStream(bodyBytes);

        std::vector<::byte> messageBytes;
        expect(FabricSerializer::Serialize(&messageBodyExample, messageBytes).IsSuccess()) << fatal;
        bodyStream.WriteBytes(messageBytes.data(), messageBytes.size());

        Message message(
            std::move(ByteBiqueRange(std::move(headerBytes))),
            std::move(ByteBiqueRange(std::move(bodyBytes))),
            Message::NullReceiveTime());

        AddMessageHeaders(message.Headers, 4);
        int testInteger = 12345;
        message.AddProperty(testInteger);

        MessageUPtr clone = message.Clone();
        clone->Headers.Add(ExampleHeader2());

        MessageBodyExample deserializedFromChunks;
        expect(clone->GetBody(deserializedFromChunks)) << fatal;
        expect(deserializedFromChunks.Key() == messageBodyExample.Key()) << fatal;
        expect(deserializedFromChunks.Value() == messageBodyExample.Value()) << fatal;

        auto result = MessageHeadersIterateAllExplicitly(clone->Headers);

        expect(result.headerNumber == 10) << fatal;
        expect(result.exampleHeaderNumber == 4) << fatal;
        expect(result.example2HeaderNumber == 4) << fatal;
        expect(result.example3HeaderNumber == 2) << fatal;

        int integerRetrieved = clone->GetProperty<int>();
        expect(integerRetrieved == integerRetrieved) << fatal;
    }

    static void TestCloneExtraHeaders()
    {
        ByteBique headerBytes;
        BiqueWriteStream headerStream(headerBytes);
        AddMessageHeaders(headerStream, 5);

        MessageBodyExample messageBodyExample(std::wstring(L"example message body key"), std::wstring(L"example message body value"));
        ByteBique bodyBytes;
        BiqueWriteStream bodyStream(bodyBytes);

        std::vector<::byte> messageBytes;
        expect(FabricSerializer::Serialize(&messageBodyExample, messageBytes).IsSuccess()) << fatal;
        bodyStream.WriteBytes(messageBytes.data(), messageBytes.size());

        Message message(
            std::move(ByteBiqueRange(std::move(headerBytes))),
            std::move(ByteBiqueRange(std::move(bodyBytes))),
            Message::NullReceiveTime());

        AddMessageHeaders(message.Headers, 4);
        int testInteger = 12345;
        message.AddProperty(testInteger);

        MessageHeaders extraHeaders;
        AddMessageHeaders(extraHeaders, 7);

        MessageUPtr clone = message.Clone(std::move(extraHeaders));

        MessageBodyExample deserializedFromChunks;
        expect(clone->GetBody(deserializedFromChunks)) << fatal;
        expect(deserializedFromChunks.Key() == messageBodyExample.Key()) << fatal;
        expect(deserializedFromChunks.Value() == messageBodyExample.Value()) << fatal;

        auto result = MessageHeadersIterateAllExplicitly(clone->Headers);

        expect(result.headerNumber == 16) << fatal;
        expect(result.exampleHeaderNumber == 7) << fatal;
        expect(result.example2HeaderNumber == 5) << fatal;
        expect(result.example3HeaderNumber == 4) << fatal;

        int integerRetrieved = clone->GetProperty<int>();
        expect(integerRetrieved == integerRetrieved) << fatal;
    }

    // This sequence of clones would cause an AV after the original was destructed.  The fix
    // was in bique.h
    static void MultipleCloneTest()
    {
        auto m0 = std::make_unique<Message>();

        m0->Headers.Add(MessageIdHeader());

        auto m2 = m0->Clone();

        m2->CheckPoint();

        auto m3 = m2->Clone();
        auto m4 = m2->Clone();

        auto m5 = m3->Clone();
        auto m6 = m2->Clone();

        m3 = nullptr;
        m5 = nullptr;

        auto m7 = m6->Clone();
    }

    static void UserBufferTest()
    {
        std::wstring state(L"STATE");
        std::wstring body(L"body");

        MessageUPtr clone;
        Common::atomic_long count(0);

        std::vector<const_buffer> buffers;
        const_buffer buffer(body.c_str(), body.size() * 2 + 2);
        buffers.push_back(buffer);

        {
            auto message = std::make_unique<Message>(buffers,
                [&count](std::vector<const_buffer> const & buffers, void * state)
                {
                    auto * myBody = reinterpret_cast<wchar_t const*>(buffers[0].data());
                    auto * stringState = static_cast<std::wstring*>(state);
                    expect(*stringState == L"STATE") << fatal;

                    expect(std::wstring(myBody) == L"body") << fatal;
                    ++count;
                },
                &state);

            // Verify the buffer is being shared
            clone = message->Clone();
        }

        // Clone out of scope, verify callback not invoked yet
        expect(count.load() == 0) << fatal;

        // Try and get the body
        std::vector<const_buffer> newBuffers;
        clone->GetBody(newBuffers);

        expect(newBuffers.size() == 1) << fatal;
        auto newBuffer = newBuffers[0];
        expect(buffer.data() == newBuffer.data()) << fatal;
        expect(buffer.size() == newBuffer.size()) << fatal;
        expect(!(&buffer == &newBuffer)) << fatal;

        clone = nullptr;

        // Callback now in
        expect(count.load() == 1) << fatal;
    }

    static void AppendFromTest()
    {
        auto message1 = std::make_unique<Message>();
        auto message2 = std::make_unique<Message>();

        std::wstring action = L"It's action time!";
        Actor::Enum actor = Actor::GenericTestActor;

        message1->Headers.Add(ActionHeader(action));
        message2->Headers.AppendFrom(message1->Headers);

        expect(message1->Action.empty()) << fatal;
        expect(message2->Action == action) << fatal;

        message2->Headers.Add(ActorHeader(actor));
        message1->Headers.AppendFrom(message2->Headers);

        expect(message2->Action.empty()) << fatal;
        expect(message2->Actor == Actor::Empty) << fatal;
        expect(message1->Action == action) << fatal;
        expect(message1->Actor == actor) << fatal;
    }

    static void DeletedHeaderByteCount()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto message1 = std::make_unique<Message>();

        std::wstring action = L"It's action time!";
        Actor::Enum actor = Actor::GenericTestActor;

        message1->Headers.Add(ActionHeader(action));
        message1->Headers.Add(ActorHeader(actor));
        message1->Headers.Add(MessageIdHeader());
        message1->Idempotent = true;
        message1->Headers.Add(RetryHeader(2));
        message1->Headers.Add(ExpectsReplyHeader(true));

        for (auto header_iter = message1->Headers.Begin(); header_iter != message1->Headers.End(); ++header_iter)
        {
            switch (header_iter->Id())
            {
            case MessageHeaderId::Actor:
            case MessageHeaderId::Idempotent: // removal of IdempotentHeader is no-op, as it is only added before sending
                message1->Headers.Remove(header_iter);
            }
        }

        const std::size_t ExpectedDeletedByteCount1 = 20;
        const std::size_t ExpectedDeletedByteCount2 = 38;

        std::cout << "Deleted bytes = " << message1->Headers.get_DeletedHeaderByteCount() << std::endl;
        expect(message1->Headers.get_DeletedHeaderByteCount() == ExpectedDeletedByteCount1) << fatal;

        auto message2 = std::make_unique<Message>();

        message2->Headers.AppendFrom(message1->Headers);

        expect(message1->Headers.get_DeletedHeaderByteCount() == 0) << fatal;
        expect(message2->Headers.get_DeletedHeaderByteCount() == ExpectedDeletedByteCount1) << fatal;

        for (auto header_iter = message2->Headers.Begin(); header_iter != message2->Headers.End(); ++header_iter)
        {
            switch (header_iter->Id())
            {
            case MessageHeaderId::Retry:
                message2->Headers.Remove(header_iter);
            }
        }

        std::cout << "Deleted bytes = " << message2->Headers.get_DeletedHeaderByteCount() << std::endl;
        expect(message2->Headers.get_DeletedHeaderByteCount() == ExpectedDeletedByteCount2) << fatal;
        std::cout << "Deleted bytes = " << message2->Headers.get_DeletedHeaderByteCount() << std::endl;

        message2->CheckPoint();
        std::cout << "Deleted bytes = " << message2->Headers.get_DeletedHeaderByteCount() << std::endl;
        expect(message2->Headers.get_DeletedHeaderByteCount() == ExpectedDeletedByteCount2) << fatal;

        message2->Headers.Compact();
        std::cout << "Deleted bytes = " << message2->Headers.get_DeletedHeaderByteCount() << std::endl;
        expect(message2->Headers.get_DeletedHeaderByteCount() == 0) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void CompactTest(bool shouldClone, bool keepClone)
    {
        Trace.WriteInfo(TraceType, "CompactTest: shouldClone = {0}, keepClone = {1}", shouldClone, keepClone);

        std::wstring action(L"MyAction");
        Actor::Enum actor = Actor::Enum::GenericTestActor;
        MessageId messageId(Common::Guid::NewGuid(), 5);
        Message message;
        bool expectsReply = true;
        int retryCount = 2;

        // Simulate incoming message headers
        ByteBique byteBique;
        BiqueWriteStream biqueStream(byteBique);
        AddHeader(biqueStream, ActionHeader(action));
        AddHeader(biqueStream, ActorHeader(actor));
        AddHeader(biqueStream, RetryHeader(0));
        AddHeader(biqueStream, MessageIdHeader(messageId));
        AddHeader(biqueStream, RelatesToHeader(messageId));
        AddHeader(biqueStream, ExpectsReplyHeader(expectsReply));

        ByteBiqueRange headerRange(std::move(byteBique));
        ByteBique bodyBique;
        ByteBiqueRange bodyRange(std::move(bodyBique));
        auto msg = std::make_unique<Message>(std::move(headerRange), std::move(bodyRange), Message::NullReceiveTime());

        AddMessageHeaders(msg->Headers, 10); 
        Trace.WriteInfo(TraceType, "after AddMessageHeaders(10), msg->Headers: {0}", msg->Headers);

        expect(msg->Headers.DeletedHeaderByteCount == 0) << fatal;

        auto removed = msg->Headers.TryRemoveHeader<RetryHeader>();
        expect(removed) << fatal;

        auto removedSharedBytes = msg->Headers.DeletedHeaderByteCount;
        Trace.WriteInfo(TraceType, "removed shared bytes: {0}", removedSharedBytes); 
        expect(removedSharedBytes > 0) << fatal;

        int toRemove = 3;
        for (auto iter = msg->Headers.Begin(); iter != msg->Headers.End();)
        {
            switch(iter->Id())
            {
                case MessageHeaderId::Example:
                case MessageHeaderId::Example2:
                case MessageHeaderId::Example3:
                    msg->Headers.Remove(iter);
                    --toRemove;
                    break;

                default:
                    ++iter;
            }

            if (toRemove == 0) break;
        }

        msg->Headers.Add(RetryHeader(retryCount));

        Trace.WriteInfo(TraceType, "after adding RetryHeader again, msg->Headers: {0}", msg->Headers);

        auto removedBeforeCompact = msg->Headers.DeletedHeaderByteCount;
        Trace.WriteInfo(TraceType, "removed byte count before compact: {0}", removedBeforeCompact); 
        expect(removedBeforeCompact > removedSharedBytes) << fatal;

        auto iterateResult = MessageHeadersIterateAllExplicitly(msg->Headers);
        expect(iterateResult.headerNumber == 13) << fatal;
        expect(iterateResult.exampleHeaderNumber == 3) << fatal;
        expect(iterateResult.example2HeaderNumber == 2) << fatal;
        expect(iterateResult.example3HeaderNumber == 2) << fatal;

        Trace.WriteInfo(TraceType, "msg->Headers: {0}", msg->Headers);
        expect(msg->Headers.Action == action) << fatal;
        expect(msg->Headers.Actor == actor) << fatal;
        expect(msg->Headers.MessageId.Guid.Equals(messageId.Guid)) << fatal;
        expect(msg->Headers.MessageId.Index == messageId.Index) << fatal;
        expect(msg->Headers.ExpectsReply == expectsReply) << fatal;
        expect(msg->Headers.RetryCount == retryCount) << fatal;

        MessageUPtr clone;
        if (shouldClone)
        {
            clone = msg->Clone();
            Trace.WriteInfo(TraceType, "clone->Header.DeletedHeaderByteCount: {0}", clone->Headers.DeletedHeaderByteCount); 
            expect(removedBeforeCompact == clone->Headers.DeletedHeaderByteCount) << fatal;

            if (!keepClone)
            {
                clone.reset();
            }
        }

        auto serializedSizeBeforeCompact = msg->Headers.SerializedSize();
        msg->Headers.Compact();
        auto serializedSizeAfterCompact = msg->Headers.SerializedSize();
        Trace.WriteInfo(TraceType, "first explicit compact: beforeSize = {0}, afterSize = {1}", serializedSizeBeforeCompact, serializedSizeAfterCompact);
        expect(serializedSizeBeforeCompact > serializedSizeAfterCompact) << fatal;

        Trace.WriteInfo(TraceType, "msg->Headers: {0}", msg->Headers);
        expect(msg->Headers.Action == action) << fatal;
        expect(msg->Headers.Actor == actor) << fatal;
        expect(msg->Headers.MessageId.Guid.Equals(messageId.Guid)) << fatal;
        expect(msg->Headers.MessageId.Index == messageId.Index) << fatal;
        expect(msg->Headers.ExpectsReply == expectsReply) << fatal;
        expect(msg->Headers.RetryCount == retryCount) << fatal;

        auto removedAfterCompact = msg->Headers.DeletedHeaderByteCount;
        Trace.WriteInfo(TraceType, "removed byte count after compact: {0}", removedAfterCompact); 
        expect(removedAfterCompact < removedBeforeCompact) << fatal;
        expect(removedAfterCompact == 0) << fatal;

        if (clone)
        {
            Trace.WriteInfo(TraceType, "clone should not be affected by compact on the original, clone->Header.DeletedHeaderByteCount: {0}", clone->Headers.DeletedHeaderByteCount); 
            expect(removedBeforeCompact == clone->Headers.DeletedHeaderByteCount) << fatal;
            expect(removedAfterCompact < clone->Headers.DeletedHeaderByteCount) << fatal;
        }

        msg->Headers.TryRemoveHeader<ExampleHeader2>();

        auto removed5 = msg->Headers.DeletedHeaderByteCount;
        Trace.WriteInfo(TraceType, "removed byte count 5: {0}", removed5);

        Trace.WriteInfo(TraceType, "msg->Headers: {0}", msg->Headers);
        expect(msg->Headers.Action == action) << fatal;
        expect(msg->Headers.Actor == actor) << fatal;
        expect(msg->Headers.MessageId.Guid.Equals(messageId.Guid)) << fatal;
        expect(msg->Headers.MessageId.Index == messageId.Index) << fatal;
        expect(msg->Headers.ExpectsReply == expectsReply) << fatal;
        expect(msg->Headers.RetryCount == retryCount) << fatal;

        iterateResult = MessageHeadersIterateAllExplicitly(msg->Headers);
        expect(iterateResult.headerNumber == 11) << fatal;
        expect(iterateResult.exampleHeaderNumber == 3) << fatal;
        expect(iterateResult.example2HeaderNumber == 0) << fatal;
        expect(iterateResult.example3HeaderNumber == 2) << fatal;

        // trigger auto compact by removing and adding repeatedly
        for(int i = 0; ; ++i)
        {
            msg->Headers.TryRemoveHeader<ExampleHeader2>();

            auto sizeBeforeAdd = msg->Headers.SerializedSize();
            msg->Headers.Add(ExampleHeader2(
                L"keyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy",
                L"valueeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee"));

            auto sizeAfterAdd = msg->Headers.SerializedSize();
            Trace.WriteInfo(TraceType, "new serialized size = {0}", sizeAfterAdd); 

            if (sizeBeforeAdd >= sizeAfterAdd) break; // auto compact happened
        }

        Trace.WriteInfo(
            TraceType,
            "after repeated removing and adding, serialized size = {0}, msg->Headers: {1}",
            msg->Headers.SerializedSize(), msg->Headers);

        expect(msg->Headers.Action == action) << fatal;
        expect(msg->Headers.Actor == actor) << fatal;
        expect(msg->Headers.MessageId.Guid.Equals(messageId.Guid)) << fatal;
        expect(msg->Headers.MessageId.Index == messageId.Index) << fatal;
        expect(msg->Headers.ExpectsReply == expectsReply) << fatal;
        expect(msg->Headers.RetryCount == retryCount) << fatal;

        iterateResult = MessageHeadersIterateAllExplicitly(msg->Headers);
        expect(iterateResult.headerNumber == 12) << fatal;
        expect(iterateResult.exampleHeaderNumber == 3) << fatal;
        expect(iterateResult.example2HeaderNumber == 1) << fatal;
        expect(iterateResult.example3HeaderNumber == 2) << fatal;

        removed = msg->Headers.TryRemoveHeader<ExampleHeader>();
        expect(removed) << fatal;

        auto removed6 = msg->Headers.DeletedHeaderByteCount; 
        Trace.WriteInfo(TraceType, "removed byte count 6: {0}", removed6); 

        serializedSizeBeforeCompact = msg->Headers.SerializedSize();
        msg->Headers.Compact();
        serializedSizeAfterCompact = msg->Headers.SerializedSize();
        Trace.WriteInfo(TraceType, "second explicit compact: beforeSize = {0}, afterSize = {1}", serializedSizeBeforeCompact, serializedSizeAfterCompact);
        expect(serializedSizeBeforeCompact > serializedSizeAfterCompact) << fatal;
        expect(msg->Headers.DeletedHeaderByteCount == 0) << fatal;

        if (clone)
        {
            expect(msg->Headers.DeletedHeaderByteCount < clone->Headers.DeletedHeaderByteCount) << fatal;

            Trace.WriteInfo(
                TraceType,
                "clone should not be affected by compact on the original: clone->Headers.DeletedHeaderByteCount = {0}",
                clone->Headers.DeletedHeaderByteCount);

            expect(clone->Headers.DeletedHeaderByteCount == removedBeforeCompact) << fatal;
        }

        Trace.WriteInfo(TraceType, "after second explicit compact, msg->Headers: {0}", msg->Headers);
        expect(msg->Headers.Action == action) << fatal;
        expect(msg->Headers.Actor == actor) << fatal;
        expect(msg->Headers.MessageId.Guid.Equals(messageId.Guid)) << fatal;
        expect(msg->Headers.MessageId.Index == messageId.Index) << fatal;
        expect(msg->Headers.ExpectsReply == expectsReply) << fatal;
        expect(msg->Headers.RetryCount == retryCount) << fatal;

        iterateResult = MessageHeadersIterateAllExplicitly(msg->Headers);
        expect(iterateResult.headerNumber == 9) << fatal;
        expect(iterateResult.exampleHeaderNumber == 0) << fatal;
        expect(iterateResult.example2HeaderNumber == 1) << fatal;
        expect(iterateResult.example3HeaderNumber == 2) << fatal;

        auto removed7 = msg->Headers.DeletedHeaderByteCount; 
        Trace.WriteInfo(TraceType, "removed byte count 7: {0}", removed7); 
        expect(removed7 < removed6) << fatal;
        expect(removed7 == 0) << fatal;

        if (clone)
        {
            Trace.WriteInfo(
                TraceType,
                "clone should not be affected by compact on the original: clone->Headers.DeletedHeaderByteCount = {0}",
                clone->Headers.DeletedHeaderByteCount);

            expect(clone->Headers.DeletedHeaderByteCount == removedBeforeCompact) << fatal;

            clone->Headers.Compact();
            Trace.WriteInfo(
                TraceType,
                "afer clone is compacted: clone->Headers.DeletedHeaderByteCount = {0}", 
                clone->Headers.DeletedHeaderByteCount);

            expect(clone->Headers.DeletedHeaderByteCount == 0) << fatal;

            TestRemoveAll(clone->Headers);
        }

        TestRemoveAll(msg->Headers);
    }

    static void Compact()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        CompactTest(false, false);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void Compact_Cloned()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        CompactTest(true, false);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void Compact_Cloned2() // keep clone alive
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        CompactTest(true, true);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    struct  VersionableMessageSample : public Serialization::FabricSerializable
    {
        std::uint32_t id_;
        bool isAwesome_;

        VersionableMessageSample()
            : id_(10)
            , isAwesome_(true)
        {
        }

        FABRIC_FIELDS_02(id_, isAwesome_);
    };

    static void VersionableMessage()
    {
        VersionableMessageSample sampleObject;

        sampleObject.id_ = 0x20;

        expect(sampleObject.isAwesome_) << fatal;

        //IKSerializable * objectPointer = &sampleObject;

        //Message message(*objectPointer);
        Message message(sampleObject);

        expect(message.Actor == Actor::Empty) << fatal;

        Actor::Enum actor = Actor::GenericTestActor;
        message.Headers.Add(ActorHeader(actor));

        expect(message.Actor == actor) << fatal;

        // The below code is simply to copy the bytes to a new buffer and construct a message from them
        bique<::byte> headersBique(1024);
        BiqueWriteStream headersWriteStream(headersBique);

        for (BiqueChunkIterator chunk = message.BeginHeaderChunks(); !(chunk == message.EndHeaderChunks()); ++chunk)
        {
            Common::const_buffer buffer = *chunk;

            headersWriteStream.WriteBytes(buffer.data(), buffer.size());
        }

        bique<::byte> bodyBique(1024);
        BiqueWriteStream bodyWriteStream(bodyBique);

        for (BufferIterator chunk = message.BeginBodyChunks(); !(chunk == message.EndBodyChunks()); ++chunk)
        {
            Common::const_buffer buffer = *chunk;

            bodyWriteStream.WriteBytes(buffer.data(), buffer.size());
        }

        ByteBiqueRange headersRange(headersBique.begin(), headersBique.end(), false);
        ByteBiqueRange bodyRange(bodyBique.begin(), bodyBique.end(),false);

        Message receivedMessage(std::move(headersRange), std::move(bodyRange), Message::NullReceiveTime());

        VersionableMessageSample deserializedSampleObject;
        receivedMessage.GetBody(deserializedSampleObject);

        expect(deserializedSampleObject.id_ == sampleObject.id_) << fatal;
        expect(deserializedSampleObject.isAwesome_ == sampleObject.isAwesome_) << fatal;
        expect(receivedMessage.Actor == actor) << fatal;
    }

    struct LargeHeader : public MessageHeader<MessageHeaderId::Example>, public Serialization::FabricSerializable
    {
        LargeHeader() {}
        LargeHeader(std::vector<::byte> && samples) : samples_(std::move(samples)) {}

        FABRIC_FIELDS_01(samples_);

    private:
        std::vector<::byte> samples_;
    };

    static void HeaderAddFailure()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Assert::DisableTestAssertInThisScope disableTestAssert;

        std::vector<::byte> v(48*1024); // two such headers will exceed 64KB header limit
        for(auto & e : v)
        {
            e = 0xff; // choose a value that avoids integer compression in serialization 
        }

        LargeHeader lh(std::move(v));

        MessageHeaders mhs;
        auto status =  mhs.Add(MessageIdHeader());
        expect(status == FabricSerializationStatus::Success) << fatal;

        status = mhs.Add(lh);
        Trace.WriteInfo(TraceType, "add first LargeHeader: {0:x}", (unsigned int)status);
        expect(status == FabricSerializationStatus::Success) << fatal;

        bool removed = mhs.TryRemoveHeader<MessageIdHeader>(); //remove MessageIdHeader to test auto-compact in Add
        expect(removed) << fatal;

        status = mhs.Add(lh);
        Trace.WriteInfo(TraceType, "add second LargeHeader: {0:x}", (unsigned int)status);
        expect(status == opensf::abi::BufferOverflow) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void SharedHeaderRemoveSaftyTest()
    {
        //Need to disable message CRC for this tset, as shared message headers are removed while sending
        auto saved = TransportConfig::GetConfig().MessageErrorCheckingEnabled;
        TransportConfig::GetConfig().MessageErrorCheckingEnabled = false;
        auto restore = Common::OnScopeExit([=] { TransportConfig::GetConfig().MessageErrorCheckingEnabled = saved; });

        auto sender = TcpDatagramTransport::CreateClient();
        auto receiver = TcpDatagramTransport::Create(L"127.0.0.1:0");

        static int replyToSend = 20;
        static int idHeaderPerMessage = 1600;
        static int testMsgBodySize = 32;

        std::wstring testAction = TTestUtil::GetGuidAction();

        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [receiver, testAction](MessageUPtr & msg, ISendTarget::SPtr const & st) -> void
            {
                for (int i = 0; i < replyToSend; ++i)
                {
                    auto clone = msg->Clone();
                    clone->Headers.Add(ActionHeader(testAction));
                    MoveUPtr<Message>  msgMover(std::move(clone));

                    Threadpool::Post([receiver, st, msgMover] () mutable {
                        receiver->SendOneWay(st, msgMover.TakeUPtr());
                    });

                    // remove header while reply is being sent to test safety
                    for (auto iter = msg->Headers.Begin(); ; )
                    {
                        iter.Remove(); //Remove move iter by one position
                        if (iter == msg->Headers.End()) break;

                        ++iter; // move iter again to skip a header
                        if (iter == msg->Headers.End()) break;

                        ++iter; // move iter again to skip a header
                        if (iter == msg->Headers.End()) break;
                    }
                }
            });

        Common::atomic_long toReceive(replyToSend);
        AutoResetEvent allReplyReceived;
        TTestUtil::SetMessageHandler(
            sender,
            testAction,
            [&allReplyReceived, &toReceive](MessageUPtr & msg, ISendTarget::SPtr const &) -> void
            {
                int msgIdHeaderCount = 0;
                for (auto iter = msg->Headers.Begin(); iter != msg->Headers.End(); ++iter)
                {
                    if (iter->Id() == MessageHeaderId::MessageId)
                    {
                        ++msgIdHeaderCount;
                    }
                }

                Trace.WriteInfo(TraceType, "sender: there are {0} MessageIdHeader on reply {1}", msgIdHeaderCount, msg->TraceId());

                expect(msgIdHeaderCount <= idHeaderPerMessage) << fatal;

                TestMessageBody msgBody;
                expect(msg->GetBody<TestMessageBody>(msgBody)) << fatal;
                expect(msgBody.Verify()) << fatal;
                expect(msgBody.size() == testMsgBodySize) << fatal;

                if (--toReceive == 0)
                {
                    allReplyReceived.Set();
                }
            });

        expect(receiver->Start().IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        auto request(std::make_unique<Message>(TestMessageBody(testMsgBodySize)));
        request->Headers.Add(ActionHeader(testAction));
        for (int i = 0; i < idHeaderPerMessage; ++i)
        {
            expect(request->Headers.Add(MessageIdHeader()) == FabricSerializationStatus::Success) << fatal;
        }

        Trace.WriteInfo(TraceType, "sender sends {0}", request->TraceId());
        sender->SendOneWay(target, std::move(request));

        bool receivedMessageOne = allReplyReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedMessageOne) << fatal;

        sender->Stop(TimeSpan::FromSeconds(10));
        receiver->Stop(TimeSpan::FromSeconds(10));
    }

    static void SharedHeaderConcurrentRemove()
    {
        //Need to disable message CRC for this tset, as shared message headers are removed while sending
        auto saved = TransportConfig::GetConfig().MessageErrorCheckingEnabled;
        TransportConfig::GetConfig().MessageErrorCheckingEnabled = false;
        auto restore = Common::OnScopeExit([=] { TransportConfig::GetConfig().MessageErrorCheckingEnabled = saved; });

        auto sender = TcpDatagramTransport::CreateClient();
        auto receiver = TcpDatagramTransport::Create(L"127.0.0.1:0");

        static int replyToSend = 20;
        static int idHeaderPerMessage = 1600;
        static int testMsgBodySize = 32;

        std::wstring testAction = TTestUtil::GetGuidAction();

        TTestUtil::SetMessageHandler(
            receiver,
            testAction,
            [receiver, testAction](MessageUPtr & msg, ISendTarget::SPtr const & st) -> void
            {
                for (int s = 0; s < replyToSend; ++s)
                {
                    auto cloneToSend = msg->Clone();

                    std::vector<MoveUPtr<Message>> clonesForHeaderRemoval;
                    for (int thr = 0; thr < 3; ++thr)
                    {
                        auto clone = msg->Clone();
                        MoveUPtr<Message>  msgMover(std::move(clone));
                        clonesForHeaderRemoval.emplace_back(msgMover);
                    }

                    for(auto & msgMover : clonesForHeaderRemoval)
                    {
                        Threadpool::Post([msgMover]() mutable
                        {
                            auto c = msgMover.TakeUPtr();
                            // remove header while reply is being sent to test safety
                            for (auto iter = c->Headers.Begin(); ; )
                            {
                                iter.Remove(); //Remove move iter by one position
                                if (iter == c->Headers.End()) break;

                                for (int skip = 0; skip < 9; ++skip)
                                {
                                    ++iter; // move iter again to skip a header
                                    if (iter == c->Headers.End()) break;
                                }
                            }
                        });
                    }

                    cloneToSend->Headers.Add(ActionHeader(testAction));
                    receiver->SendOneWay(st, std::move(cloneToSend));
                }
            });

        Common::atomic_long toReceive(replyToSend);
        AutoResetEvent allReplyReceived;
        TTestUtil::SetMessageHandler(
            sender,
            testAction,
            [&allReplyReceived, &toReceive](MessageUPtr & msg, ISendTarget::SPtr const &) -> void
            {
                int msgIdHeaderCount = 0;
                for (auto iter = msg->Headers.Begin(); iter != msg->Headers.End(); ++iter)
                {
                    if (iter->Id() == MessageHeaderId::MessageId)
                    {
                        ++msgIdHeaderCount;
                    }
                }

                Trace.WriteInfo(TraceType, "sender: there are {0} MessageIdHeader on reply {1}", msgIdHeaderCount, msg->TraceId());

                expect(msgIdHeaderCount <= idHeaderPerMessage) << fatal;

                TestMessageBody msgBody;
                expect(msg->GetBody<TestMessageBody>(msgBody)) << fatal;
                expect(msgBody.Verify()) << fatal;
                expect(msgBody.size() == testMsgBodySize) << fatal;

                if (--toReceive == 0)
                {
                    allReplyReceived.Set();
                }
            });

        expect(receiver->Start().IsSuccess()) << fatal;
        expect(sender->Start().IsSuccess()) << fatal;

        ISendTarget::SPtr target = sender->ResolveTarget(receiver->ListenAddress());
        expect(target) << fatal;

        auto request(std::make_unique<Message>(TestMessageBody(testMsgBodySize)));
        request->Headers.Add(ActionHeader(testAction));
        for (int i = 0; i < idHeaderPerMessage; ++i)
        {
            expect(request->Headers.Add(MessageIdHeader()) == FabricSerializationStatus::Success) << fatal;
        }

        Trace.WriteInfo(TraceType, "sender sends {0}", request->TraceId());
        sender->SendOneWay(target, std::move(request));

        bool receivedMessageOne = allReplyReceived.WaitOne(TimeSpan::FromSeconds(30));
        expect(receivedMessageOne) << fatal;

        sender->Stop(TimeSpan::FromSeconds(10));
        receiver->Stop(TimeSpan::FromSeconds(10));
    }

    static const boost::ut::suite<"MessageTests"> tests = []
    {
        using boost::ut::operator""_test;
        "MessageTests/StatusErrorPreservesHeaderFaultPrecedence"_test = []
        {
            Assert::DisableTestAssertInThisScope disableTestAssert;
            Message message;
            expect(message.GetStatusError().IsSuccess());
            message.Fault(opensf::abi::InvalidParameter);
            expect(NtStatusInterop::Matches(message.GetStatusError(), opensf::abi::InvalidParameter));
            message.Headers.Fault(FabricSerializationStatus::InsufficientResources);
            expect(NtStatusInterop::Matches(message.GetStatusError(), FabricSerializationStatus::InsufficientResources));
        };

        "MessageTests/NativeBufferSizeOverflow"_test = []
        {
            Assert::DisableTestAssertInThisScope disableTestAssert;
            constexpr auto limit = std::numeric_limits<std::uint32_t>::max();
            auto const oversized = static_cast<std::size_t>(limit) + 1;
            std::vector<const_buffer> buffers{const_buffer(nullptr, oversized)};
            expect(buffers.front().size() == oversized) << fatal;
            Message message(buffers, [](auto const &, void *) {}, nullptr);
            expect(message.SerializedBodySize() == limit);
            expect(message.GetStatus() == opensf::abi::BufferOverflow);
        };

        "MessageTests/SerializedSizeOverflow"_test = []
        {
            Assert::DisableTestAssertInThisScope disableTestAssert;
            // Size accounting only reads the buffer descriptors, not the payload.
            constexpr auto limit = std::numeric_limits<std::uint32_t>::max();
            std::vector<const_buffer> buffers{const_buffer(nullptr, limit)};
            Message message(buffers, [](auto const &, void *) {}, nullptr);
            expect(message.SerializedSize() == limit);
            expect(message.IsValid);
            expect(message.Headers.Add(ExpectsReplyHeader(true)) == FabricSerializationStatus::Success) << fatal;
            expect(message.SerializedSize() == limit);
            expect(message.GetStatus() == opensf::abi::BufferOverflow);
        };

        "MessageTests/MergeFragmentedStream"_test = []
        {
            auto stream = KtlFabricSerializer::CreateSerializableStream();
            std::vector<std::uint8_t> payload(80 * 1024);
            for (std::size_t i = 0; i < payload.size(); ++i)
                payload[i] = static_cast<std::uint8_t>(i % 251);
            expect(stream->WriteRawBytes(static_cast<std::uint32_t>(payload.size()), payload.data()) >= 0) << fatal;
            std::size_t count = 0;
            expect(stream->GetAllBuffers(nullptr, count) == K_STATUS_BUFFER_TOO_SMALL) << fatal;
            expect(count > 16) << fatal;

            KBuffer::SPtr merged;
            expect(KtlFabricSerializer::CreateKBufferFromStream(*stream, merged) >= 0) << fatal;
            stream.reset();
            expect(merged->QuerySize() == payload.size()) << fatal;
            expect(std::memcmp(merged->GetBuffer(), payload.data(), payload.size()) == 0);
        };
        "MessageTests/SerializeOnce_SingleThread"_test = SerializeOnce_SingleThread;
        "MessageTests/SerializeOnce_MultiThread"_test = SerializeOnce_MultiThread;
        "MessageTests/SerializeOnceWithBufferMerging_SingleThread"_test = SerializeOnceWithBufferMerging_SingleThread;
        "MessageTests/SerializeOnceWithBufferMerging_MultiThread"_test = SerializeOnceWithBufferMerging_MultiThread;
        "MessageTests/SerializeOnce_NoCopy_SingleThread"_test = SerializeOnce_NoCopy_SingleThread;
        "MessageTests/SerializeOnce_NoCopy_MultipleThread"_test = SerializeOnce_NoCopy_MultipleThread;
        "MessageTests/TestSimpleExampleHeader"_test = TestSimpleExampleHeader;
        "MessageTests/EnumerateAllHeaderOfSimpleType"_test = EnumerateAllHeaderOfSimpleType;
        "MessageTests/RequestInstanceAndIpcHeaderRoundTrip"_test = RequestInstanceAndIpcHeaderRoundTrip;
        "MessageTests/ActivityAndTimeoutFromMessage"_test = ActivityAndTimeoutFromMessage;
        "MessageTests/CommonHeaders"_test = CommonHeaders;
        "MessageTests/MessageProperty"_test = MessageProperty;
        "MessageTests/SimpleMessage"_test = SimpleMessage;
        "MessageTests/DeepCopyIncomingMessage"_test = DeepCopyIncomingMessage;
        "MessageTests/DeepCopyOutgoingMessage"_test = DeepCopyOutgoingMessage;
        "MessageTests/MessageHeadersTryReadFirstTest"_test = MessageHeadersTryReadFirstTest;
        "MessageTests/BiqueChunkIteratorTest"_test = BiqueChunkIteratorTest;
        "MessageTests/MessageHeadersAppendFromTest"_test = MessageHeadersAppendFromTest;
        "MessageTests/CloneTest_SharedHeaderNoCopy"_test = CloneTest_SharedHeaderNoCopy;
        "MessageTests/TestCloneWithoutExtraHeaders"_test = TestCloneWithoutExtraHeaders;
        "MessageTests/TestCloneExtraHeaders"_test = TestCloneExtraHeaders;
        "MessageTests/MultipleCloneTest"_test = MultipleCloneTest;
        "MessageTests/UserBufferTest"_test = UserBufferTest;
        "MessageTests/AppendFromTest"_test = AppendFromTest;
        "MessageTests/DeletedHeaderByteCount"_test = DeletedHeaderByteCount;
        "MessageTests/Compact"_test = Compact;
        "MessageTests/Compact_Cloned"_test = Compact_Cloned;
        "MessageTests/Compact_Cloned2"_test = Compact_Cloned2;
        "MessageTests/VersionableMessage"_test = VersionableMessage;
        "MessageTests/HeaderAddFailure"_test = HeaderAddFailure;
        "MessageTests/SharedHeaderRemoveSaftyTest"_test = SharedHeaderRemoveSaftyTest;
        "MessageTests/SharedHeaderConcurrentRemove"_test = SharedHeaderConcurrentRemove;
    };
    }
}
