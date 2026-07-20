#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "argparse/argparse.hpp"
#include "spdlog/spdlog.h"
#include "spdlog/fmt/ranges.h"

#include "encoder.h"

using namespace argparse;
using namespace spdlog;
using namespace std;

int configure_logging(level::level_enum);
int parse_parameters(int, char*[]);

int main(int num_args, char* args[])
{
    int result = configure_logging(level::debug);
    if (result) { error("Failed to configure logging. Exiting."); return EXIT_FAILURE; }

    result = parse_parameters(num_args, args);
    if (result) { error("Failed to parse CLI arguments. Exiting."); return EXIT_FAILURE; }

	return EXIT_SUCCESS;
}

int configure_logging(level::level_enum log_level = level::debug)
{
    set_level(log_level);

	return EXIT_SUCCESS;
}

int parse_parameters(int num_args, char* args[])
{
    ArgumentParser argparse("SecureExport");

    argparse.add_argument("-v", "--verbose")
        .default_value(false);

    // Export mode parameters.
    ArgumentParser export_mode("export");
    export_mode.add_group("Export options");
    export_mode.add_argument("-s", "--input_strings")
        .help("Input strings to export")
        .nargs(argparse::nargs_pattern::at_least_one);
    export_mode.add_argument("-i", "--input_files")
        .help("Path to input file(s) to export")
        .nargs(argparse::nargs_pattern::at_least_one);
    export_mode.add_argument("-o", "--output_dir")
        .default_value(".\\out\\")
        .help("Path to dump exported files.");
	export_mode.add_argument("-p", "--password")
        .default_value("infected")
        .help("Provide a password to encrypt the export with.");
    argparse.add_subparser(export_mode);

    // Decode mode parameters.
    // ArgumentParser decode_mode("decode");
    // decode_mode.add_group("Decode options");
    // argparse->add_subparser(decode_mode);

	try
	{
		info("Parsing input parameters.");
        argparse.parse_args(num_args, args);
	}
	catch (const runtime_error& err)
	{
		error(err.what());
		cerr << argparse;
        return EXIT_FAILURE;
	}

    // Export routine
    if (argparse.is_subcommand_used("export"))
    {
        debug("Export subcommand provided.");
        try
        {
            if (export_mode.is_used("--input_strings"))
            {
                vector<string> input_strings = export_mode.get<vector<string>>("--input_strings");
                debug("--input_strings provided: {}", input_strings);

                // This should never be reached since .required() is used.
                if (input_strings.empty())  { warn("Too few arguments for '--input_strings'."); }

                for(string str : input_strings) { qrcode_routine(str.c_str()); }
            }

            if (export_mode.is_used("--input_files"))
            {
                vector<string> input_files = export_mode.get<vector<string>>("--input_files");
                debug("--input_files provided: {}", input_files);

                // This should never be reached since .required() is used.
                if (input_files.empty())  { warn("Too few arguments for '--input_files'."); }

                for(string str : input_files) 
                {
                    // TODO: Implement logic.
                    debug(str);
                }
            }
        }
        catch (const std::exception& err)
        {
            error(err.what());
            return EXIT_FAILURE;
        }
    }

    // Decode routine
    else 
    {
        debug("decode mode");
    }

	return EXIT_SUCCESS;
}
