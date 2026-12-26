#include <string>
#include "Common/CryptoUtility.Linux.h"
#include <utility>
#include <openssl/evp.h>
#include <openssl/x509.h>
#include "Common/ByteBuffer.h"
#include "Common/CryptoBitBlob.h"
#include "Common/FormatHandler.h"
#include "Common/Types.h"
#include "Common/X509PubKey.h"
#include <boost/test/unit_test.hpp>

namespace Common
{
    BOOST_AUTO_TEST_SUITE(OpenSslTests)

    BOOST_AUTO_TEST_CASE(Sha256)
    {
        ByteBuffer digest;
        BOOST_REQUIRE(LinuxCryptUtil().ComputeHash({'a', 'b', 'c'}, digest).IsSuccess());
        BOOST_REQUIRE_EQUAL(formatString("{0}", CryptoBitBlob(std::move(digest))),
            "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    }

    BOOST_AUTO_TEST_CASE(HmacSha512)
    {
        // RFC 4231, test case 1.
        std::string const message = "Hi There";
        ByteBuffer data(message.begin(), message.end());
        ByteBuffer digest;
        BOOST_REQUIRE(LinuxCryptUtil().ComputeHmac(data, ByteBuffer(20, 0x0b), digest).IsSuccess());
        BOOST_REQUIRE_EQUAL(formatString("{0}", CryptoBitBlob(std::move(digest))),
            "87aa7cdea5ef619d4ff0b4241a1d6cb02379f4e2ce4ec2787ad0b30545e17cde"
            "daa833b7d6b8a702038b274eaea3f4e4be9d914eeb61f1702e696c203a126854");
    }

    BOOST_AUTO_TEST_CASE(PublicKeyOutlivesCertificate)
    {
        PrivKeyContext key(EVP_PKEY_Q_keygen(nullptr, nullptr, "EC", "prime256v1"));
        X509Context certificate(X509_new());
        BOOST_REQUIRE(key.get() && certificate.get());
        BOOST_REQUIRE_EQUAL(X509_set_pubkey(certificate.get(), key.get()), 1);
        X509PubKey first(certificate.get());
        X509PubKey second(certificate.get());
        certificate.reset();
        BOOST_REQUIRE(first == second);
    }

    BOOST_AUTO_TEST_SUITE_END()
}
