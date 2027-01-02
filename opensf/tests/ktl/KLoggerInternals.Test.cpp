#include <cstddef>

import std;
import boost.ut;
import opensf.ktl.logger.metadata;
import opensf.ktl.logger.service;

using boost::ut::expect;
using boost::ut::fatal;

void CheckServiceQueue(KAllocator& allocator)
{
    struct Completion
    {
        KEvent restarted;
        KEvent stopped;
        ktl::StatusCode status = ktl::status::pending;

        void Restart(ServiceWrapper& service)
        {
            status = service.ActivateQueue();
            restarted.SetEvent();
        }

        void Stop(ServiceWrapper&) { stopped.SetEvent(); }
    } completion;

    auto failOpen = [](WrappedServiceBase::SPtr&, ServiceWrapper&, ServiceWrapper::Operation&,
                       KAllocator&, std::uint32_t) { return ktl::status::unsuccessful; };
    ServiceWrapper::SPtr service = new (KTL_TAG_TEST, allocator) ServiceWrapper(failOpen);
    expect(service && service->Status() == ktl::status::success) << fatal;
    expect(service->ActivateQueue() == ktl::status::success) << fatal;
    ServiceWrapper::Operation::SPtr operation;
    expect(ServiceWrapper::Operation::Create(operation, *service, allocator, KTL_TAG_TEST) == ktl::status::success) << fatal;
    KSynchronizer done;
    operation->StartOpenOperation(nullptr, done);
    expect(done.WaitForCompletion(5000) == ktl::status::unsuccessful) << fatal;
    expect(service->GetObjectState() == ServiceWrapper::Closed && !service->GetUnderlyingService());

    service->DeactivateQueue({&completion, &Completion::Restart});
    expect(completion.restarted.WaitUntilSet(5000) && completion.status == ktl::status::success) << fatal;
    operation->Reuse();
    operation->StartCreateOperation(nullptr, done);
    expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;
    service->DeactivateQueue({&completion, &Completion::Stop});
    expect(completion.stopped.WaitUntilSet(5000)) << fatal;
}

void CheckMetadataCopies(KAllocator& allocator, std::filesystem::path file, std::wstring_view path)
{
    using Header = MBInfoAccess::MBInfoHeader;
    constexpr std::uint32_t block = 4096;
    KGuid id;
    id.CreateNew();
    MBInfoAccess::SPtr metadata;
    auto create = [&](std::uint32_t count, std::uint32_t size) {
        return MBInfoAccess::Create(metadata, KGuid{}, path, KtlLogContainerId(id), count, size, allocator, KTL_TAG_TEST);
    };
    expect(create(1, 0) == ktl::status::invalid_parameter && !metadata);
    expect(create(1u << 20, block) == ktl::status::invalid_parameter && !metadata);

    // On NTFS the two metadata copies live in an alternate stream of this file.
    expect(std::ofstream(file, std::ios::binary).good()) << fatal;
    file += ":MBInfo";
    expect(create(1, block) == ktl::status::success) << fatal;
    KSynchronizer done;
    metadata->StartInitializeMetadataBlock(nullptr, nullptr, done);
    expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;

    auto readGeneration = [&] {
        metadata->Reuse();
        metadata->StartOpenMetadataBlock(nullptr, done);
        expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;
        MBInfoAccess::AsyncReadSectionContext::SPtr read;
        expect(metadata->CreateAsyncReadSectionContext(read) == ktl::status::success) << fatal;
        KIoBuffer::SPtr data;
        read->StartReadSection(std::uint64_t{0} - block, block, false, &data, nullptr, done);
        expect(done.WaitForCompletion(5000) == ktl::status::invalid_parameter && !data) << fatal;
        read->Reuse();
        read->StartReadSection(0, block, false, &data, nullptr, done);
        expect(done.WaitForCompletion(5000) == ktl::status::success && data && data->First()) << fatal;
        auto const* header = static_cast<Header const*>(data->First()->GetBuffer());
        expect(header->BlockChecksum != 0);
        metadata->Reuse();
        metadata->StartCloseMetadataBlock(nullptr, done);
        expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;
        return header->Generation;
    };
    auto damage = [&](std::uint32_t offset) {
        std::fstream stream(file, std::ios::in | std::ios::out | std::ios::binary);
        stream.exceptions(std::ios::badbit | std::ios::failbit);
        stream.seekp(offset + offsetof(Header, ChecksumSize));
        std::uint32_t size = block + 1;
        stream.write(reinterpret_cast<char const*>(&size), sizeof(size));
        stream.close();
    };

    auto latest = readGeneration();
    damage(block);
    expect(readGeneration() + 1 == latest);
    damage(0);
    metadata->Reuse();
    metadata->StartOpenMetadataBlock(nullptr, done);
    expect(done.WaitForCompletion(5000) == K_STATUS_LOG_STRUCTURE_FAULT);
}
