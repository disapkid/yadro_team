#include <sorter.hpp>

#include <cstdlib>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

constexpr int default_ram_limit = 1024 * 1024;
const char* default_delay_config = "delays.conf";

bool looks_like_integer(const std::string& value) {
    if (value.empty()) {
        return false;
    }

    for (char symbol : value) {
        if (symbol < '0' || symbol > '9') {
            return false;
        }
    }

    return true;
}

int parse_ram_limit(const std::string& value) {
    char* end = nullptr;
    long long parsed = std::strtoll(value.c_str(), &end, 10);

    if (*end != '\0' || parsed <= 0 || parsed > std::numeric_limits<int>::max()) {
        throw std::runtime_error("Invalid RAM limit: " + value);
    }

    return static_cast<int>(parsed);
}

void print_usage(const char* program) {
    std::cerr << "Usage: " << program
              << " <input_file> <output_file> [ram_limit_bytes] [delay_config]\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 3 || argc > 5) {
        print_usage(argv[0]);
        return 1;
    }

    try {
        std::string input_path = argv[1];
        std::string output_path = argv[2];
        int ram_limit = default_ram_limit;
        std::string config_path = default_delay_config;

        if (argc == 4) {
            if (looks_like_integer(argv[3])) {
                ram_limit = parse_ram_limit(argv[3]);
            } else {
                config_path = argv[3];
            }
        } else if (argc == 5) {
            if (looks_like_integer(argv[3])) {
                ram_limit = parse_ram_limit(argv[3]);
                config_path = argv[4];
            } else {
                config_path = argv[3];
                ram_limit = parse_ram_limit(argv[4]);
            }
        }

        DelayConfig delay_config(config_path);

        Tape input_tape(input_path, delay_config);
        SortTape::sort(input_tape, output_path, ram_limit);
    } catch (const std::exception& exception) {
        std::cerr << "Error: " << exception.what() << '\n';
        return 1;
    }

    return 0;
}
