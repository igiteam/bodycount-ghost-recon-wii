#pragma once

#include <array>
#include <cstdint>

#include "../guest_memory.h"

namespace bodycount::fov
{
  // Row vectors, as the game keeps them: the translation is in 12..14.
  using Matrix = std::array<float, 16>;

  inline Matrix LoadMatrix(const uint8_t *bytes)
  {
    Matrix matrix;
    for (uint32_t i = 0; i < 16; ++i)
    {
      matrix[i] = guest::LoadF32(bytes, i * 4);
    }
    return matrix;
  }

  inline void StoreMatrix(uint8_t *bytes, const Matrix &matrix)
  {
    for (uint32_t i = 0; i < 16; ++i)
    {
      guest::StoreF32(bytes, i * 4, matrix[i]);
    }
  }

  inline Matrix Multiply(const Matrix &a, const Matrix &b)
  {
    Matrix product{};
    for (size_t row = 0; row < 4; ++row)
    {
      for (size_t column = 0; column < 4; ++column)
      {
        for (size_t i = 0; i < 4; ++i)
        {
          product[row * 4 + column] += a[row * 4 + i] * b[i * 4 + column];
        }
      }
    }
    return product;
  }

  // Of a matrix that only rotates and moves.
  inline Matrix Inverse(const Matrix &matrix)
  {
    Matrix inverse{};
    inverse[15] = 1.0f;
    for (size_t row = 0; row < 3; ++row)
    {
      for (size_t column = 0; column < 3; ++column)
      {
        inverse[row * 4 + column] = matrix[column * 4 + row];
        inverse[12 + row] -= matrix[12 + column] * matrix[row * 4 + column];
      }
    }
    return inverse;
  }
} // namespace bodycount::fov
