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
