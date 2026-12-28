#pragma once
struct NormalizationParameters {
  float Min;
  float Max;
  float DxStep;
  float DyStep;
};

namespace s21 {

class Figure;
void Normalize(Figure &figure);

} // namespace s21
