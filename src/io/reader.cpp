#include "castle/io/reader.hpp"
#include "castle/io/format.hpp"
#include "io/json/jsonParser.hpp"
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace castle::nbt::io {

  Format fileType(std::string_view name) {
    if (name.contains(".json")) {
      return Format::JSON;
    }
    if (name.contains(".nbt")) {
      return Format::NBT;
    }
    if (name.contains(".snbt")) {
      return Format::SNBT;
    }
    throw std::runtime_error("can't find out file type");
  }

  [[nodiscard]] Nbt read(const std::filesystem::path& path, Format format) {

    if (format == Format::AUTO) {
      format = fileType(path.filename().string());
    }
    std::ifstream stream(path);

    if (!stream.is_open()) {
      throw std::runtime_error("Failed to open file");
    }

    std::string data{std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};

    switch (format) {
    case Format::JSON: {
      JsonParser p(data);
      return p.parse();
    }
    case Format::SNBT:
      throw std::runtime_error("not impletemed");
      break;
    case Format::NBT:
      throw std::runtime_error("not impletemed");
      break;
    default:
      throw std::runtime_error("not impletemed");
      break;
    }
  }
  [[nodiscard]] Nbt readSNbt(const std::filesystem::path& path, SNbtOptions option) {
  }
  [[nodiscard]] Nbt readNbt(const std::filesystem::path& path, NbtOptions option) {
  }

  [[nodiscard]] Nbt read(std::istream& stream, Format format) {
  }

  [[nodiscard]] Nbt read(std::span<const std::uint8_t> data, Format format) {
  }

} // namespace castle::nbt::io
