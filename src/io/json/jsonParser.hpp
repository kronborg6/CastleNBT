#pragma once

#include "castle/nbt.hpp"
#include <cstdint>
#include <string_view>
namespace castle::nbt::io {
  enum TagType {
    Byte,
    Short,
    Int,
    Long,
    Float,
    Double,
  };
  struct JsonReadOptions {
      std::vector<TagType> integerTypes{TagType::Int, TagType::Long};

      std::vector<TagType> floatingPointTypes{TagType::Double};
  };
  class JsonParser {
    public:
      explicit JsonParser(std::string_view data, JsonReadOptions option = {}) : _data(data) {
        _options = option;
      }

      [[nodiscard]] Nbt parse();

      void print();

    private:
      std::string_view _data;
      std::size_t _offset = 0;
      JsonReadOptions _options;

      Nbt parseValue(const std::string& name);
      Nbt parseObject(const std::string& name);
      Nbt parseArray(const std::string& name);
      Nbt parseNumber(const std::string& name);
      Nbt parseInteger(const std::string& name, std::int64_t value);
      Nbt parseDecimal(const std::string& name, double value);
      Nbt parseString(const std::string& name);
      Nbt parseBoolean(const std::string& name);
      Nbt parseNull(const std::string& name);
      void expect(std::string_view expected);

      void skipWhitespace();

      char peek(const std::uint16_t& forward = 0) const;
      char consume();
      bool eof() const;
  };
} // namespace castle::nbt::io
