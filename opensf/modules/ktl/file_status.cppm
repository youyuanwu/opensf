export module opensf.ktl.file_status;

import std;
export import opensf.ktl.status;

export namespace ktl::file
{
    StatusCode to_status(std::error_code error);

    inline StatusCode transfer_status(std::error_code error, std::size_t bytes)
    {
        // KTL treats EOF before any data as a failed transfer.
        return !error && !bytes ? status::internal_error : to_status(error);
    }
}
