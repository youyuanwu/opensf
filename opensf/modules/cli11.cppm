module;

#include <CLI/CLI.hpp>

export module opensf.cli11;

export namespace CLI
{
    using ::CLI::App;
    using ::CLI::ExistingDirectory;
    using ::CLI::MultiOptionPolicy;
    using ::CLI::Option;
    using ::CLI::ParseError;
}
