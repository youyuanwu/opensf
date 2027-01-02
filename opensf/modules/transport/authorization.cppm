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

    struct name_rule
    {
        std::string name;
        std::vector<ssc::bytes> issuer_thumbprints;
    };

    // Linux Fabric compares just the subjectPublicKey bits, not the algorithm or parameters.
    [[nodiscard]] ssc::result<bool> match_peer_key_value(
        ssc::x509::certificate const & local, ssc::x509::certificate const & remote)
    {
        auto value = [](ssc::x509::certificate const & certificate) -> ssc::result<ssc::bytes>
        {
            auto key = certificate.public_key();
            if (!key) return std::unexpected(key.error());
            return key->encoded_key_value();
        };
        auto local_key = value(local);
        if (!local_key) return std::unexpected(local_key.error());
        auto remote_key = value(remote);
        if (!remote_key) return std::unexpected(remote_key.error());
        if (local_key->empty() || remote_key->empty())
            return std::unexpected(ssc::error{ssc::crypto::key_errc::invalid_key_encoding, "empty peer public key"});
        return *local_key == *remote_key;
    }

    class issuer_keys
    {
    public:
        [[nodiscard]] ssc::result<void> add(ssc::x509::certificate_collection const & certificates)
        {
            for (auto const & certificate : certificates)
            {
                auto digest = fingerprint(certificate);
                if (!digest) return std::unexpected(digest.error());
                keys_.insert(std::move(digest->value));
            }
            return {};
        }

        [[nodiscard]] ssc::result<bool> matches(ssc::x509::certificate const & issuer) const
        {
            if (keys_.empty()) return false;
            auto digest = fingerprint(issuer);
            if (!digest) return std::unexpected(digest.error());
            return keys_.contains(digest->value);
        }

    private:
        static ssc::result<ssc::crypto::digest> fingerprint(ssc::x509::certificate const & certificate)
        {
            auto key = certificate.public_key();
            if (!key) return std::unexpected(key.error());
            return key->spki_fingerprint(ssc::crypto::hash_algorithm::sha256);
        }

        std::set<ssc::bytes> keys_;
    };

    class certificate_policy
    {
    public:
        using peer_match = ssc::result<bool> (*)(ssc::x509::certificate const & local, ssc::x509::certificate const & remote);

        [[nodiscard]] static ssc::result<certificate_policy> create(
            std::vector<thumbprint_pin> pins, std::vector<name_rule> names, peer_match match = nullptr)
        {
            if (pins.empty() && names.empty() && !match)
                return std::unexpected(ssc::error{ssc::errc::invalid_argument, "empty certificate policy"});

            certificate_policy policy;
            policy.peer_match_ = match;
            for (auto & pin : pins)
            {
                if (pin.legacy_sha1.size() != 20)
                    return std::unexpected(ssc::error{ssc::errc::invalid_argument, "SHA-1 thumbprint length"});
                auto [rule, inserted] = policy.pins_.emplace(std::move(pin.legacy_sha1), pin.require_chain);
                if (!inserted && rule->second != pin.require_chain)
                    return std::unexpected(ssc::error{ssc::errc::invalid_argument, "conflicting thumbprint rules"});
            }
            for (auto const & rule : names)
            {
                if (rule.name.empty() || rule.name.starts_with(' ') || rule.name.ends_with(' ') ||
                    std::ranges::any_of(rule.name, [](unsigned char c) { return c < 32 || c > 126 || c == '*'; }) ||
                    std::ranges::any_of(rule.issuer_thumbprints, [](auto const & pin) { return pin.size() != 20; }))
                    return std::unexpected(ssc::error{ssc::errc::invalid_argument, "invalid X.509 name or issuer"});
            }
            policy.names_ = std::move(names);
            for (std::size_t i = 0; i < policy.names_.size(); ++i)
                if (dns_name(policy.names_[i].name)) policy.dns_rules_.push_back(i);
            return policy;
        }

        void restrict_issuers(issuer_keys keys)
        {
            issuer_keys_ = std::make_shared<issuer_keys const>(std::move(keys));
        }

        [[nodiscard]] ssc::tls::ssl_client_authentication_options client_options(
            std::string host, std::optional<ssc::x509::certificate> local = {}) const
        {
            ssc::tls::ssl_client_authentication_options options{std::move(host), {},
                [policy = *this, local = std::move(local)](auto const & peer) { return policy.admit(peer, false, local); }};
            for (auto index : dns_rules_) options.additional_target_hosts.push_back(names_[index].name);
            return options;
        }

        [[nodiscard]] ssc::tls::ssl_server_authentication_options server_options(
            std::optional<ssc::x509::certificate> local = {}) const
        {
            return {true, {}, [policy = *this, local = std::move(local)](auto const & peer)
                { return policy.admit(peer, true, local); }};
        }

        [[nodiscard]] ssc::result<bool> matches_admitted_client(ssc::tls::peer_validation_result const & peer) const
        {
            using enum ssc::tls::validation_stage_status;
            if (!peer.accepted || peer.stages.callback != passed || peer.stages.name != not_requested ||
                !peer.certificate || !peer.chain || peer_match_)
                return std::unexpected(ssc::error{ssc::errc::invalid_state, "expected admitted client and explicit rules"});

            return admit({&*peer.certificate, &*peer.chain, peer.errors, peer.stages, peer.matched_target_indices},
                true, {});
        }

    private:
        certificate_policy() = default;

        static bool dns_name(std::string_view name)
        {
            // Other literal names are client CNs only. Do not turn numeric names into IP SAN rules.
            if (name.size() > 253) return false;
            for (;;)
            {
                auto dot = name.find('.');
                auto label = name.substr(0, dot);
                if (label.empty() || label.size() > 63 || label.front() == '-' || label.back() == '-' ||
                    label.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-") != label.npos)
                    return false;
                if (dot == name.npos)
                    return label.find_first_not_of("0123456789") != label.npos &&
                        !label.starts_with("0x") && !label.starts_with("0X");
                name.remove_prefix(dot + 1);
            }
        }

        [[nodiscard]] ssc::result<bool> admit(ssc::tls::peer_validation_context const & peer, bool inbound,
            std::optional<ssc::x509::certificate> const & local) const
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

            auto expected = stages.name == failed ? errors::remote_certificate_name_mismatch : errors::none;
            bool trusted = peer.chain->trusted && stages.path == passed &&
                peer.chain->status == flags::none && peer.errors == expected;
            bool untrusted_root = !peer.chain->trusted && stages.path == failed &&
                peer.chain->status == flags::untrusted_root &&
                peer.errors == (expected | errors::remote_certificate_chain_errors);
            if (!trusted && !untrusted_root) return false;
            if (peer_match_)
            {
                if (!local) return std::unexpected(ssc::error{ssc::errc::invalid_state, "missing local peer identity"});
                auto match = peer_match_(*local, *peer.certificate);
                if (!match || *match) return match;
            }
            if (!pins_.empty())
            {
                auto digest = peer.certificate->legacy_sha1_thumbprint();
                if (!digest) return std::unexpected(digest.error());
                auto rule = pins_.find(*digest);
                if (rule != pins_.end())
                    return trusted || !rule->second;
            }
            if (!trusted || names_.empty() || (inbound ? stages.name != not_requested : stages.name != passed))
                return false;

            auto const & path = peer.chain->elements;
            if (issuer_keys_)
            {
                if (path.size() < 2) return false;
                auto allowed = issuer_keys_->matches(path[1].cert);
                if (!allowed || !*allowed) return allowed;
            }
            ssc::bytes issuer;
            if (path.size() > 1 && std::ranges::any_of(names_, [](auto const & rule)
                { return !rule.issuer_thumbprints.empty(); }))
            {
                auto digest = path[1].cert.legacy_sha1_thumbprint();
                if (!digest) return std::unexpected(digest.error());
                issuer = std::move(*digest);
            }
            if (!inbound)
            {
                // Index zero is the socket destination, never an implicit Fabric allowlist entry.
                return std::ranges::any_of(peer.matched_target_indices, [&](auto target)
                {
                    return target > 0 && target <= dns_rules_.size() &&
                        allows_issuer(names_[dns_rules_[target - 1]], issuer);
                });
            }
            return match_client(*peer.certificate, issuer);
        }

        static bool allows_issuer(name_rule const & rule, ssc::bytes const & issuer)
        {
            return rule.issuer_thumbprints.empty() ||
                (!issuer.empty() && std::ranges::contains(rule.issuer_thumbprints, issuer));
        }

        [[nodiscard]] ssc::result<bool> match_client(
            ssc::x509::certificate const & certificate, ssc::bytes const & issuer) const
        {
            using eku = ssc::x509::enhanced_key_usage;
            auto usage = certificate.get_extension<eku>();
            if (!usage) return std::unexpected(usage.error());
            if (*usage && std::ranges::contains((*usage)->value.purposes, eku::client_auth) &&
                !std::ranges::contains((*usage)->value.purposes, eku::server_auth))
            {
                auto subject = certificate.subject_name();
                if (!subject) return std::unexpected(subject.error());
                for (auto const & attribute : subject->rdns() | std::views::join)
                {
                    if (attribute.oid != "2.5.4.3") continue;
                    auto fold = [](char c) { return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c; };
                    return attribute.text && std::ranges::any_of(names_, [&](auto const & rule)
                    {
                        return allows_issuer(rule, issuer) && std::ranges::equal(*attribute.text, rule.name,
                            std::ranges::equal_to{}, fold, fold);
                    });
                }
                return false;
            }

            // Legacy Linux uses host matching even inbound for dual-purpose or absent EKU.
            for (auto index : dns_rules_)
            {
                auto const & rule = names_[index];
                if (!allows_issuer(rule, issuer)) continue;
                auto match = certificate.matches_hostname(rule.name);
                if (!match) return std::unexpected(match.error());
                if (*match) return true;
            }
            return false;
        }

        std::map<ssc::bytes, bool> pins_;
        std::vector<name_rule> names_;
        std::vector<std::size_t> dns_rules_;
        std::shared_ptr<issuer_keys const> issuer_keys_;
        peer_match peer_match_ = nullptr;
    };

    [[nodiscard]] ssc::result<ssc::tls::remote_certificate_validation_callback>
    pin_thumbprints(std::vector<thumbprint_pin> pins)
    {
        auto policy = certificate_policy::create(std::move(pins), {});
        if (!policy) return std::unexpected(policy.error());
        return policy->server_options().remote_certificate_validation_callback;
    }
}
