export module opensf.os.identity;
import std;

export namespace opensf::os
{
    struct user_info
    {
        std::string name;
        std::string home_directory;
    };

    std::expected<user_info, std::error_code> current_user();
    std::expected<bool, std::error_code> token_membership(void * token, std::span<std::uint8_t const> sid);

    // Names are UTF-8. A missing account returns no_such_file_or_directory.
    // Explicit group members need not include users whose primary group this is.
    std::expected<std::vector<std::string>, std::error_code> group_members(std::string const & group);
    std::expected<std::vector<std::string>, std::error_code> user_groups(std::string const & user);
    std::expected<std::string, std::error_code> user_comment(std::string const & user);
}
