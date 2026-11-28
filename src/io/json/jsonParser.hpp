#pragma once

#include "castle/nbt.hpp"
#include <cstdint>
#include <string_view>
namespace castle::nbt::io {
  class JsonParser {
    public:
      explicit JsonParser(std::string_view data) : _data(data) {
      }

      [[nodiscard]] Nbt parse();

      void print();

    private:
      std::string_view _data;
      std::size_t _offset = 0;

      Nbt parseValue(const std::string& name);
      Nbt parseObject(const std::string& name);
      Nbt parseArray(const std::string& name);
      Nbt parseNumber(const std::string& name);
      Nbt parseString(const std::string& name);
      Nbt parseBoolean(const std::string& name);
      Nbt parseNull(const std::string& name);

      void skipWhitespace();

      char peek(const std::uint16_t& forward = 0) const;
      char consume();
      bool eof() const;
  };
} // namespace castle::nbt::io
