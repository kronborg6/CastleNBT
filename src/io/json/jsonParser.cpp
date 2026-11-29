#include "io/json/jsonParser.hpp"
#include "castle/nbt.hpp"
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <iterator>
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
      consume();
      return parseBoolean(name);

    case 'n':
      consume();
      return parseNull(name);

    default:
      if (peek() == '-' || (peek() >= '0' && peek() <= '9')) {
        return parseNumber(name);
      }

      throw std::runtime_error("Invalid JSON value");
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
        std::cout << "name: " << item.name() << "\nvalue: ";
        item.print();
        object.add(item);

        skipWhitespace();
        if (peek() != ',') {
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
    return Nbt::makeIntArray("");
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

  // make a boolean
  Nbt JsonParser::parseBoolean(const std::string& name) {
    return Nbt::makeCompound("");
  }

  // need a make null
  Nbt JsonParser::parseNull(const std::string& name) {
    return Nbt::makeCompound("");
  }

  // need to check what kind of number
  Nbt JsonParser::parseNumber(const std::string& name) {
    std::size_t start = _offset;
    std::string value;

    while (!eof()) {
      char next = consume();
      if (peek() == '\n' || peek() == ',') {
        value.assign(_data.begin() + start, _data.begin() + _offset);
        break;
      }
    }
    const bool isFloatingPoint = value.find_first_of(".eE") != std::string_view::npos;

    if (isFloatingPoint) {
      auto num = std::stod(value);
      const float floatValue = static_cast<float>(num);

      if (static_cast<double>(floatValue) == num) {
        return Nbt::makeFloat(name, floatValue);
      }

      return Nbt::makeDouble(name, num);
    } else {
      std::int64_t number = std::stoi(value);
      if (std::in_range<std::int8_t>(number)) {
        return Nbt::makeByte(name, static_cast<std::int8_t>(number));
      }
      if (std::in_range<std::int16_t>(number)) {
        return Nbt::makeShort(name, static_cast<std::int16_t>(number));
      }
      if (std::in_range<std::int32_t>(number)) {
        return Nbt::makeInt(name, static_cast<std::int32_t>(number));
      }

      return Nbt::makeLong(name, number);
    }
  }
} // namespace castle::nbt::io
