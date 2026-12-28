#pragma once
#include "../geometry/scene.h"
#include <string>

namespace s21 {

class BaseFileReader {
public:
  virtual ~BaseFileReader() = default;
  virtual Scene ReadScene(const std::string &path) = 0;
};

class FileReader : public BaseFileReader {
public:
  Scene ReadScene(const std::string &path) override;
};
} // namespace s21
