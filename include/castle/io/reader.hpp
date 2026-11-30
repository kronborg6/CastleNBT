#pragma once

#include "castle/io/format.hpp"
#include "castle/nbt.hpp"
#include <filesystem>

namespace castle::nbt::io {
  struct NbtOptions {
      int id = 1;
  };

  struct SNbtOptions {
      int id = 1;
  };
  [[nodiscard]] Nbt read(const std::filesystem::path& path, Format format = Format::AUTO);
  [[nodiscard]] Nbt readSNbt(const std::filesystem::path& path, SNbtOptions option = {});
  [[nodiscard]] Nbt readNbt(const std::filesystem::path& path, NbtOptions option = {});

  [[nodiscard]] Nbt read(std::istream& stream, Format format = Format::NBT);

  [[nodiscard]] Nbt read(std::span<const std::uint8_t> data, Format format = Format::NBT);

} // namespace castle::nbt::io
