export module opensf.os.network;
import std;

export namespace opensf::os
{
    struct ipv4_prefix
    {
        std::uint32_t network_order_address;
        std::uint32_t prefix_length;
    };

    // Adapter names are UTF-8. Retain all addresses in native enumeration order.
    using adapter_prefixes = std::map<std::string, std::vector<ipv4_prefix>>;
    using adapter_addresses = std::map<std::string, std::vector<std::string>>;

    std::expected<adapter_prefixes, std::error_code> ipv4_addresses_by_adapter(bool friendly_names = false);
    std::expected<std::vector<std::string>, std::error_code> ipv4_dns_servers();
    std::expected<adapter_addresses, std::error_code> ipv4_dns_servers_by_adapter();
    std::expected<adapter_addresses, std::error_code> ipv4_gateways_by_adapter();
}
