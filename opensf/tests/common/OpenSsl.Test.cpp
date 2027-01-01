#include "Common/CryptoUtility.Linux.h"
#include <openssl/evp.h>
#include <openssl/x509.h>
#include "Common/ByteBuffer.h"
#include "Common/CryptoBitBlob.h"
#include "Common/Types.h"
#include "Common/X509PubKey.h"

import std;
import boost.ut;
import opensf.common.formatting;

int main()
{
    using namespace boost::ut;
    using namespace Common;

    "MemoryBioRoundTrip"_test = []
    {
        ByteBuffer bytes{std::byte{0}, std::byte{0xff}, std::byte{0x42}};
        auto bio = ByteBufferToBioMem(bytes);
        auto buffer = BioMemToByteBuffer2(bio.get());
        expect(std::ranges::equal(bytes, std::span(buffer.data(), buffer.size())));
        expect(BioMemToByteBuffer(bio.get()).empty());

        auto copy = ByteBuffer2ToBioMem(buffer);
        expect(BioMemToByteBuffer(copy.get()) == bytes);
        auto empty = CreateBioMemFromBufferAndSize(nullptr, 0);
        expect(BioMemToByteBuffer2(empty.get()).empty());
    };

    "IncompleteBioTransfersFail"_test = []
    {
        BIO * first = nullptr;
        BIO * second = nullptr;
        expect(BIO_new_bio_pair(&first, 2, &second, 2) == 1) << fatal;
        BioUPtr writer(first);
        BioUPtr reader(second);
        ByteBuffer input{std::byte{1}, std::byte{2}, std::byte{3}};
        expect(!TryWriteBioMem(writer.get(), input));
        expect(BIO_ctrl_pending(reader.get()) == 2u);
        ByteBuffer output(input.size());
        expect(!TryReadBioMem(reader.get(), output));
        expect(output[0] == input[0] && output[1] == input[1]);
        expect(BIO_ctrl_pending(reader.get()) == 0u);
    };

    "Sha256"_test = []
    {
        ByteBuffer digest;
        expect(LinuxCryptUtil().ComputeHash({std::byte{'a'}, std::byte{'b'}, std::byte{'c'}}, digest).IsSuccess()) << fatal;
        expect(formatString("{0}", CryptoBitBlob(std::move(digest))) ==
            "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") << fatal;
    };

    "HmacSha512"_test = []
    {
        // RFC 4231, test case 1.
        std::string const message = "Hi There";
        ByteBuffer data(std::from_range, std::as_bytes(std::span(message)));
        ByteBuffer digest;
        expect(LinuxCryptUtil().ComputeHmac(data, ByteBuffer(20, std::byte{0x0b}), digest).IsSuccess()) << fatal;
        expect(formatString("{0}", CryptoBitBlob(std::move(digest))) ==
            "87aa7cdea5ef619d4ff0b4241a1d6cb02379f4e2ce4ec2787ad0b30545e17cde"
            "daa833b7d6b8a702038b274eaea3f4e4be9d914eeb61f1702e696c203a126854") << fatal;
    };

    "HmacMissingKeyPreservesOutput"_test = []
    {
        ByteBuffer digest{std::byte{0x42}};
        auto error = LinuxCryptUtil().ComputeHmac({}, {}, digest);
        expect(error.IsError(ErrorCodeValue::OperationFailed)) << fatal;
        expect(digest == ByteBuffer{std::byte{0x42}});
    };

    "PublicKeyOutlivesCertificate"_test = []
    {
        PrivKeyContext key(EVP_PKEY_Q_keygen(nullptr, nullptr, "EC", "prime256v1"));
        X509Context certificate(X509_new());
        expect(key.get() && certificate.get()) << fatal;
        expect(eq(X509_set_pubkey(certificate.get(), key.get()), 1)) << fatal;
        X509PubKey first(certificate.get());
        X509PubKey second(certificate.get());
        certificate.reset();
        expect(first == second) << fatal;
    };
}
