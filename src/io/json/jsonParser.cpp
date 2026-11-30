#include "io/json/jsonParser.hpp"
#include "castle/nbt.hpp"
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace castle::nbt::io {

  void JsonParser::skipWhitespace() {
    while (_offset <= _data.size()) {
      const char c = _data[_offset];

      if (c != ' ' && c != '\n' && c != '\r' && c != '\t') {
        break;
      }

      ++_offset;
    }
  }

  bool JsonParser::eof() const {
    return _offset >= _data.size();
  }

  char JsonParser::peek(const std::uint16_t& forward) const {
    if (eof() || forward >= _data.size() - _offset) {
      throw std::out_of_range("Unexpected end of input");
    }

    return _data[_offset + forward];
  }

  char JsonParser::consume() {
    if (eof()) {
      throw std::out_of_range("Unexpected end of JSON input");
    }

    const char c = peek();
    ++_offset;
    return c;
  }

  void JsonParser::print() {
    auto tempO = _offset;
    auto tempD = _data;

    std::cout << "Data size: " << _data.size() << std::endl;

    while (!eof()) {
      skipWhitespace();

      if (eof())
        break;

      std::cout << consume() << "\n";
    }
    _offset = tempO;
    _data = tempD;
  }

  Nbt JsonParser::parse() {
    std::cout << "Data size: " << _data.size() << std::endl;

    skipWhitespace();

    Nbt object = parseValue("");

    return object;
  }

  Nbt JsonParser::parseValue(const std::string& name) {
    skipWhitespace();

    switch (peek()) {
    case '{':
      consume();
      return parseObject(name);

    case '[':
      consume();
      return parseArray(name);

    case '"':
      consume();
      return parseString(name);

    case 't':
    case 'f':
      return parseBoolean(name);

    case 'n':
      return parseNull(name);

    default:
      if (peek() == '-' || (peek() >= '0' && peek() <= '9')) {
        return parseNumber(name);
      }

      throw std::runtime_error(std::string("Invalid JSON value: ") + peek());
    }
  }

  Nbt JsonParser::parseObject(const std::string& name) {

    std::ptrdiff_t nameStart = -1;
    std::ptrdiff_t nameEnd = -1;
    std::string itemName;

    bool lastItem = false;

    Nbt object = Nbt::makeCompound(name);

    while (!eof()) {
      if (nameStart == -1) {
        skipWhitespace();
      }

      char next = consume();
      if (next == '"' && nameStart == -1) {
        nameStart = _offset;
      } else if (next == '"' && nameStart != -1 && peek() == ':') {
        nameEnd = _offset - 1;
        consume();

        itemName.assign(_data.begin() + nameStart, _data.begin() + nameEnd);
        Nbt item = parseValue(itemName);
        // std::cout << "name: " << item.name() << "\nvalue: ";
        // item.print();
        object.add(item);

        skipWhitespace();
        if (peek() == '}') {
          consume();
          return object;
        }
        nameStart = -1;
        nameEnd = -1;
        itemName.clear();
      }
    }

    return object;
  }

  // check what kind of array
  Nbt JsonParser::parseArray(const std::string& name) {
    Nbt list = Nbt::makeList(name);
    while (!eof()) {

      auto v = parseValue("");
      v.print();
      list.append(v);
      skipWhitespace();

      if (peek() == ',' || peek() == '\n') {
        consume();
      }
      if (peek() == ']') {
        consume();
        return list;
      }
    }
    throw std::out_of_range("no end of list");
  }

  Nbt JsonParser::parseString(const std::string& name) {
    std::string value;

    std::size_t start = _offset;

    while (!eof()) {
      char next = consume();
      if (next != '\\' && peek() == '"') {
        consume();
        value.assign(_data.begin() + start, _data.begin() + _offset - 1);
        break;
      }
    }
    // std::cout << "name: " << name << "\nvalue: " << value << std::endl;
    return Nbt::makeString(name, value);
  }

  Nbt JsonParser::parseNull(const std::string& name) {
    expect("null");

    return Nbt::makeByte(name, 0);
  }

  Nbt JsonParser::parseBoolean(const std::string& name) {
    if (peek() == 't') {
      expect("true");
      return Nbt::makeByte(name, 1);
    }

    expect("false");
    return Nbt::makeByte(name, 0);
  }
  void JsonParser::expect(std::string_view expected) {
    for (const char c : expected) {
      if (eof() || consume() != c) {
        throw std::runtime_error(std::format("Expected '{}' at offset {}", expected, _offset));
      }
    }
  }

  // need to check what kind of number
  Nbt JsonParser::parseNumber(const std::string& name) {
    std::size_t start = _offset;

    while (!eof()) {
      const char c = peek();

      if ((c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.' || c == 'e' || c == 'E') {
        consume();
      } else {
        break;
      }
    }

    const std::string value{_data.substr(start, _offset - start)};

    const bool isFloatingPoint = value.find_first_of(".eE") != std::string_view::npos;

    std::size_t parsed = 0;

    if (isFloatingPoint) {
      auto num = std::stod(value, &parsed);

      if (parsed != value.size()) {
        throw std::invalid_argument("Invalid decimal");
      }

      return parseDecimal(name, num);
    } else {
      const auto num = std::stoll(value, &parsed);

      if (parsed != value.size()) {
        throw std::invalid_argument("Invalid integer");
      }

      return parseInteger(name, num);
    }
  }

  Nbt JsonParser::parseInteger(const std::string& name, std::int64_t value) {
    for (const auto type : _options.integerTypes) {
      switch (type) {
      case castle::nbt::io::TagType::Byte:
        if (std::in_range<std::int8_t>(value)) {
          return Nbt::makeByte(name, static_cast<std::int8_t>(value));
        }
        break;
      case castle::nbt::io::TagType::Short:
        if (std::in_range<std::int16_t>(value)) {
          return Nbt::makeShort(name, static_cast<std::int16_t>(value));
        }
        break;
      case castle::nbt::io::TagType::Int:
        if (std::in_range<std::int32_t>(value)) {
          return Nbt::makeInt(name, static_cast<std::int32_t>(value));
        }
        break;
      case castle::nbt::io::TagType::Long:
        if (std::in_range<std::int64_t>(value)) {
          return Nbt::makeLong(name, static_cast<std::int64_t>(value));
        }
        break;
      default:
        throw std::invalid_argument("Invalid integaer tag type");
      }
    }
    throw std::out_of_range("Number does not fit any allowed integer type");
  }
  Nbt JsonParser::parseDecimal(const std::string& name, double value) {
    for (const auto type : _options.floatingPointTypes) {
      switch (type) {
      case Float:
        if (value >= std::numeric_limits<float>::lowest() &&
            value <= std::numeric_limits<float>::max()) {
          const auto floatValue = static_cast<float>(value);

          if (floatValue != 0.0f || value == 0.0) {
            return Nbt::makeFloat(name, floatValue);
          }
        }
        break;
      case Double:
        return Nbt::makeDouble(name, value);
      default:
        throw std::invalid_argument("Invalid floating-point tag type");
      }
    }
    throw std::out_of_range("Number does not fit any allowed decimal type");
  }
} // namespace castle::nbt::io
