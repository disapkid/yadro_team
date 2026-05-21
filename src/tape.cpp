#include <tape.hpp>

#include <chrono>
#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <thread>

DelayConfig::DelayConfig(uint64_t read_d,   uint64_t write_d,  
                         uint64_t move_f_d, uint64_t move_b_d, uint64_t rewind_d) :

                         read_delay(read_d), write_delay(write_d), move_forward_delay(move_f_d),
                         move_back_delay(move_b_d), rewind_delay(rewind_d) {}

DelayConfig::DelayConfig(const std::string& path)
    : read_delay(0),
      write_delay(0),
      move_forward_delay(0),
      move_back_delay(0),
      rewind_delay(0) {
    std::ifstream file(path);

    if(!file.is_open()) {
        throw std::runtime_error("Cannot open config file: " + path);
    }

    std::string line;
    uint64_t line_number = 0;
    while (std::getline(file, line)) {
        ++line_number;

        std::istringstream stream(line);
        std::string delay_type;
        if (!(stream >> delay_type) || delay_type[0] == '#') {
            continue;
        }

        int64_t delay_value = 0;
        std::string extra;
        if (!(stream >> delay_value) || (stream >> extra) || delay_value < 0) {
            throw std::runtime_error("Invalid config line " + std::to_string(line_number));
        }

        if (delay_type == "read" || delay_type == "read_delay") {
            read_delay = static_cast<uint64_t>(delay_value);
        } else if (delay_type == "write" || delay_type == "write_delay") {
            write_delay = static_cast<uint64_t>(delay_value);
        } else if (delay_type == "move_forward" || delay_type == "move_f_delay") {
            move_forward_delay = static_cast<uint64_t>(delay_value);
        } else if (delay_type == "move_back" || delay_type == "move_b_delay") {
            move_back_delay = static_cast<uint64_t>(delay_value);
        } else if (delay_type == "rewind" || delay_type == "rewind_delay") {
            rewind_delay = static_cast<uint64_t>(delay_value);
        } else {
            throw std::runtime_error("Unknown delay type: " + delay_type);
        }
    }
}

uint64_t DelayConfig::get_read_delay() const {
    return read_delay;
}

uint64_t DelayConfig::get_write_delay() const {
    return write_delay;
}

uint64_t DelayConfig::get_move_f_delay() const {
    return move_forward_delay;
}

uint64_t DelayConfig::get_move_b_delay() const {
    return move_back_delay;
}

uint64_t DelayConfig::get_rewind_delay() const {
    return rewind_delay;
}

Tape::Tape(const std::string& path_, DelayConfig d) : delay(d), path(path_) {
    tape.open(path, std::ios::binary | std::ios::in | std::ios::out);

    if(!tape.is_open()) {
        throw std::runtime_error("Cannot open file");
    }

    tape.seekg(0, std::ios::end);
    auto bytes_size = static_cast<uint64_t>(tape.tellg());

    if (bytes_size % sizeof(int32_t) != 0) {
        throw std::runtime_error("Tape file size is not aligned to int32_t cells");
    }

    size = bytes_size / sizeof(int32_t);

    tape.seekg(0);
    tape.seekp(0);
}

Tape::Tape(const std::string& path_, DelayConfig d, uint64_t size_) : delay(d), path(path_), size(size_) {
    auto parent = std::filesystem::path(path).parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent);
    }

    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    f.close();

    tape.open(path, std::ios::binary | std::ios::in | std::ios::out);

    if(!tape.is_open()) {
        throw std::runtime_error("Cannot open file");
    }
}

Tape::Tape(DelayConfig d, uint64_t lim, int id) : delay(d), size(lim) {
    std::filesystem::create_directories("tmp");

    std::string path_ = "tmp/tape_" + std::to_string(id) + ".bin";
    path = path_;

    std::ofstream f(path_, std::ios::binary | std::ios::trunc);
    f.close();

    tape.open(path_, std::ios::binary | std::ios::in | std::ios::out);

    if(!tape.is_open()) {
        throw std::runtime_error("Cannot create tmp tape");
    }
}

void Tape::move_forward() {
    using namespace std::chrono;

    auto delay_ = delay.get_move_f_delay();
    std::this_thread::sleep_for(milliseconds(delay_));

    if(position < size) {
        position++;
        tape.seekg(position * sizeof(int32_t));
        tape.seekp(position * sizeof(int32_t));
    } else {
        throw std::out_of_range("Out of range (end)");
    }
}

void Tape::move_back() {
    using namespace std::chrono;

    auto delay_ = delay.get_move_b_delay();
    std::this_thread::sleep_for(milliseconds(delay_));

    if(position > 0) {
        position--;
        tape.seekg(position * sizeof(int32_t));
        tape.seekp(position * sizeof(int32_t));
    } else {
        throw std::out_of_range("Out of range (begin)");
    }
}

void Tape::rewind() {
    using namespace std::chrono;

    auto delay_ = delay.get_rewind_delay();
    std::this_thread::sleep_for(milliseconds(delay_));

    tape.seekg(0);
    tape.seekp(0);

    position = 0;
}

int32_t Tape::read_data() {
    using namespace std::chrono;

    std::this_thread::sleep_for(milliseconds(delay.get_read_delay()));

    if (position >= size) {
        throw std::out_of_range("Out of range (read)");
    }

    int32_t val = 0;

    tape.clear();
    tape.seekg(position * sizeof(int32_t));
    tape.read(reinterpret_cast<char*>(&val), sizeof(val));

    if (!tape) {
        throw std::runtime_error("Cannot read data");
    }

    tape.seekg(position * sizeof(int32_t));
    tape.seekp(position * sizeof(int32_t));
    return val;
}

void Tape::write_data(int32_t data) {
    using namespace std::chrono;

    std::this_thread::sleep_for(milliseconds(delay.get_write_delay()));

    if (position >= size) {
        throw std::out_of_range("Out of range (write)");
    }

    tape.clear();
    tape.seekp(position * sizeof(int32_t));
    tape.write(reinterpret_cast<const char*>(&data), sizeof(data));

    tape.flush();

    if (!tape) {
        throw std::runtime_error("Cannot write data");
    }

    tape.seekg(position * sizeof(int32_t));
    tape.seekp(position * sizeof(int32_t));
}

bool Tape::is_begin() const {
    return position == 0;
}

bool Tape::is_end() const {
    return position == size;
}

uint64_t Tape::get_size() const {
    return size;
}

DelayConfig Tape::get_delay_config() const {
    return delay;
}
