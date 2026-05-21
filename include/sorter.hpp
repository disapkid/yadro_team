#pragma once
#include <tape.hpp>

#include <string>

class SortTape final {
public:
    static void sort(Tape& tape, const std::string& res_path, int ram_lim);
};
