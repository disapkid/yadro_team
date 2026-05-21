#include <sorter.hpp>

#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <vector>

namespace {

struct RunInfo {
    std::string path;
    uint64_t size;
};

std::filesystem::path temp_dir() {
    return std::filesystem::path("tmp");
}

void clear_temp_files() {
    namespace fs = std::filesystem;

    fs::create_directories(temp_dir());
    for (const auto& entry : fs::directory_iterator(temp_dir())) {
        if (!entry.is_regular_file()) {
            continue;
        }

        auto filename = entry.path().filename().string();
        if (filename.rfind("run_", 0) == 0 || filename.rfind("tape_", 0) == 0) {
            fs::remove(entry.path());
        }
    }
}

std::string make_run_path(uint64_t id) {
    return (temp_dir() / ("run_" + std::to_string(id) + ".bin")).string();
}

void move_forward_if_needed(Tape& tape, uint64_t current_index, uint64_t total) {
    if (current_index + 1 < total) {
        tape.move_forward();
    }
}

void write_to_output(Tape& output, int32_t value, uint64_t& written, uint64_t total) {
    output.write_data(value);
    move_forward_if_needed(output, written, total);
    ++written;
}

void copy_tape(const RunInfo& source, const std::string& result_path, DelayConfig delay) {
    Tape source_tape(source.path, delay);
    Tape result_tape(result_path, delay, source.size);

    for (uint64_t index = 0; index < source.size; ++index) {
        int32_t value = source_tape.read_data();
        result_tape.write_data(value);

        move_forward_if_needed(source_tape, index, source.size);
        move_forward_if_needed(result_tape, index, source.size);
    }
}

RunInfo merge_runs(const RunInfo& left,
                   const RunInfo& right,
                   uint64_t output_id,
                   DelayConfig delay) {
    Tape left_tape(left.path, delay);
    Tape right_tape(right.path, delay);

    RunInfo merged{make_run_path(output_id), left.size + right.size};
    Tape output_tape(merged.path, delay, merged.size);

    uint64_t left_read = 0;
    uint64_t right_read = 0;
    uint64_t written = 0;

    bool has_left = left.size > 0;
    bool has_right = right.size > 0;
    int32_t left_value = 0;
    int32_t right_value = 0;

    if (has_left) {
        left_value = left_tape.read_data();
        left_read = 1;
    }

    if (has_right) {
        right_value = right_tape.read_data();
        right_read = 1;
    }

    while (has_left || has_right) {
        if (has_right && (!has_left || right_value < left_value)) {
            write_to_output(output_tape, right_value, written, merged.size);

            if (right_read < right.size) {
                right_tape.move_forward();
                right_value = right_tape.read_data();
                ++right_read;
            } else {
                has_right = false;
            }
        } else {
            write_to_output(output_tape, left_value, written, merged.size);

            if (left_read < left.size) {
                left_tape.move_forward();
                left_value = left_tape.read_data();
                ++left_read;
            } else {
                has_left = false;
            }
        }
    }

    return merged;
}

} 

void SortTape::sort(Tape& tape, const std::string& res_path, int ram_lim) {
    namespace fs = std::filesystem;

    if (ram_lim < static_cast<int>(sizeof(int32_t))) {
        throw std::runtime_error("RAM limit must fit at least one int32_t value");
    }

    clear_temp_files();

    DelayConfig delay = tape.get_delay_config();
    uint64_t input_size = tape.get_size();
    uint64_t chunk_capacity = static_cast<uint64_t>(ram_lim) / sizeof(int32_t);

    if (input_size == 0) {
        Tape result_tape(res_path, delay, 0);
        return;
    }

    tape.rewind();

    std::vector<RunInfo> runs;
    std::vector<int32_t> buffer;
    buffer.reserve(chunk_capacity);

    uint64_t processed = 0;
    uint64_t run_id = 0;

    while (processed < input_size) {
        buffer.clear();

        while (processed < input_size && buffer.size() < chunk_capacity) {
            buffer.push_back(tape.read_data());
            move_forward_if_needed(tape, processed, input_size);
            ++processed;
        }

        std::sort(buffer.begin(), buffer.end());

        RunInfo run{make_run_path(run_id++), static_cast<uint64_t>(buffer.size())};
        Tape run_tape(run.path, delay, run.size);
        for (uint64_t index = 0; index < run.size; ++index) {
            run_tape.write_data(buffer[index]);
            move_forward_if_needed(run_tape, index, run.size);
        }

        runs.push_back(run);
    }

    while (runs.size() > 1) {
        std::vector<RunInfo> next_runs;
        next_runs.reserve((runs.size() + 1) / 2);

        for (uint64_t index = 0; index < runs.size(); index += 2) {
            if (index + 1 == runs.size()) {
                next_runs.push_back(runs[index]);
                continue;
            }

            RunInfo merged = merge_runs(runs[index], runs[index + 1], run_id++, delay);
            fs::remove(runs[index].path);
            fs::remove(runs[index + 1].path);
            next_runs.push_back(merged);
        }

        runs = std::move(next_runs);
    }

    copy_tape(runs.front(), res_path, delay);
    fs::remove(runs.front().path);
}
