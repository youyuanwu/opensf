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
}
