#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

std::uint16_t read_u16(std::istream& input) {
    std::uint8_t bytes[2]{};
    input.read(reinterpret_cast<char*>(bytes), sizeof(bytes));
    if (!input) throw std::runtime_error("unexpected end of file");
    return static_cast<std::uint16_t>(bytes[0] | (bytes[1] << 8));
}

std::uint32_t read_u32(std::istream& input) {
    std::uint8_t bytes[4]{};
    input.read(reinterpret_cast<char*>(bytes), sizeof(bytes));
    if (!input) throw std::runtime_error("unexpected end of file");
    return static_cast<std::uint32_t>(bytes[0] | (bytes[1] << 8) |
                                     (bytes[2] << 16) | (bytes[3] << 24));
}

std::string read_fourcc(std::istream& input) {
    char value[4]{};
    input.read(value, sizeof(value));
    if (!input) throw std::runtime_error("unexpected end of file");
    return {value, sizeof(value)};
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: wav_inspector <file.wav>\n";
        return 2;
    }

    try {
        std::ifstream input(argv[1], std::ios::binary);
        if (!input) throw std::runtime_error("cannot open input file");

        const auto riff = read_fourcc(input);
        const auto file_size_minus_8 = read_u32(input);
        const auto wave = read_fourcc(input);
        if (riff != "RIFF" || wave != "WAVE") {
            throw std::runtime_error("not a RIFF/WAVE file");
        }

        std::cout << "container: RIFF/WAVE\n"
                  << "declared_size: " << file_size_minus_8 + 8 << " bytes\n";

        bool found_format = false;
        bool found_data = false;
        while (input && !(found_format && found_data)) {
            const auto chunk_id = read_fourcc(input);
            const auto chunk_size = read_u32(input);
            if (chunk_id == "fmt ") {
                const auto audio_format = read_u16(input);
                const auto channels = read_u16(input);
                const auto sample_rate = read_u32(input);
                const auto byte_rate = read_u32(input);
                const auto block_align = read_u16(input);
                const auto bits_per_sample = read_u16(input);
                std::cout << "audio_format: " << audio_format << "\n"
                          << "channels: " << channels << "\n"
                          << "sample_rate: " << sample_rate << " Hz\n"
                          << "byte_rate: " << byte_rate << " bytes/s\n"
                          << "block_align: " << block_align << " bytes\n"
                          << "bits_per_sample: " << bits_per_sample << "\n";
                if (chunk_size > 16) input.seekg(chunk_size - 16, std::ios::cur);
                found_format = true;
            } else if (chunk_id == "data") {
                std::cout << "data_size: " << chunk_size << " bytes\n";
                found_data = true;
                input.seekg(chunk_size, std::ios::cur);
            } else {
                input.seekg(chunk_size + (chunk_size % 2), std::ios::cur);
            }
        }

        if (!found_format || !found_data) {
            throw std::runtime_error("WAV file has no complete fmt/data chunks");
        }
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}
