export module opensf.os.network;
import std;

export namespace opensf::os
{
    enum class ip_family { any, ipv4, ipv6 };

    struct ip_address
    {
        ip_family family;
        // Network byte order. IPv4 uses the first four bytes.
        std::array<std::uint8_t, 16> bytes{};
        std::uint32_t scope_id = 0;
    };

    // Preserve native order and duplicates. An empty host selects this machine.
    std::expected<std::vector<ip_address>, std::error_code> resolve_tcp_addresses(
        std::string_view host, ip_family family = ip_family::any);
    std::expected<std::vector<ip_address>, std::error_code> local_addresses(ip_family family = ip_family::any);
    // Unlike fully_qualified_hostname(), do not fall back to the short hostname.
    std::expected<std::string, std::error_code> canonical_hostname();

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
