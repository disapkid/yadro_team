#pragma once
#include <cstdint>
#include <fstream>
#include <string>

class DelayConfig final {
public:
    DelayConfig(uint64_t read_d,   uint64_t write_d,  
                uint64_t move_f_d, uint64_t move_b_d, uint64_t rewind_d);

    DelayConfig(const std::string& path);

    uint64_t get_read_delay() const;
    uint64_t get_write_delay() const;

    uint64_t get_move_f_delay() const;
    uint64_t get_move_b_delay() const;
    uint64_t get_rewind_delay() const;

private:
    uint64_t read_delay;
    uint64_t write_delay;

    uint64_t move_forward_delay;
    uint64_t move_back_delay;
    uint64_t rewind_delay;
};

class ITape {
public:
    virtual void move_forward() = 0;
    virtual void move_back() = 0;
    virtual void rewind() = 0;

    virtual int32_t read_data() = 0;
    virtual void write_data(int32_t data) = 0;

    virtual ~ITape() = default;
};

class Tape final : public ITape {
public:
    Tape(const std::string& path_, DelayConfig d);
    Tape(const std::string& path_, DelayConfig d, uint64_t size_);
    Tape(DelayConfig d, uint64_t lim, int id);

    void        move_forward() override;
    void        move_back() override;
    void        rewind() override;

    int32_t     read_data() override;
    void        write_data(int32_t data) override;

    bool        is_begin() const;
    bool        is_end() const;

    uint64_t    get_size() const;
    DelayConfig get_delay_config() const;

    ~Tape() noexcept = default;
private:
    DelayConfig delay;
    uint64_t position = 0;
    uint64_t size;

    std::fstream tape;
    std::string path;
};
