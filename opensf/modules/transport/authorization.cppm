export module opensf.transport.authorization;
import std;
import ssc.tls;

export namespace opensf::transport::authorization
{
    struct thumbprint_pin
    {
        ssc::bytes legacy_sha1;
        bool require_chain = true;
    };

    [[nodiscard]] ssc::result<ssc::tls::remote_certificate_validation_callback>
    pin_thumbprints(std::vector<thumbprint_pin> pins)
    {
        if (pins.empty())
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "empty thumbprint policy"});

        std::map<ssc::bytes, bool> rules;
        for (auto & pin : pins)
        {
            if (pin.legacy_sha1.size() != 20)
                return std::unexpected(ssc::error{ssc::errc::invalid_argument, "SHA-1 thumbprint length"});
            auto [rule, inserted] = rules.emplace(std::move(pin.legacy_sha1), pin.require_chain);
            if (!inserted && rule->second != pin.require_chain)
                return std::unexpected(ssc::error{ssc::errc::invalid_argument, "conflicting thumbprint rules"});
        }

        return [rules = std::move(rules)](ssc::tls::peer_validation_context const & peer) -> ssc::result<bool>
        {
            using errors = ssc::tls::ssl_policy_errors;
            using flags = ssc::x509::chain_status_flags;
            using enum ssc::tls::validation_stage_status;
            if (!peer.certificate || !peer.chain || peer.chain->elements.empty() ||
                !std::ranges::equal(peer.certificate->raw_data(), peer.chain->elements.front().cert.raw_data()))
                return false;

            auto const & stages = peer.stages;
            if (stages.purpose != passed || stages.name == incomplete ||
                (stages.revocation != not_requested && stages.revocation != passed))
                return false;

            auto digest = peer.certificate->legacy_sha1_thumbprint();
            if (!digest) return std::unexpected(digest.error());
            auto rule = rules.find(*digest);
            if (rule == rules.end()) return false;

            // A Fabric thumbprint identifies the leaf instead of the TCP target name.
            auto expected = stages.name == failed ? errors::remote_certificate_name_mismatch : errors::none;
            if (peer.chain->trusted)
                return stages.path == passed && peer.chain->status == flags::none && peer.errors == expected;

            return !rule->second && stages.path == failed && peer.chain->status == flags::untrusted_root &&
                peer.errors == (expected | errors::remote_certificate_chain_errors);
        };
    }
}
