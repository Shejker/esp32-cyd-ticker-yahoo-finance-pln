#pragma once
#include <algorithm>

namespace Display {
constexpr int width = 320, height = 240;
constexpr int switchLeft = 196, switchRight = 267;

struct Grid {
  int count, columns, rows, cellWidth, cellHeight, top;

  static Grid quotes(int count, int top, int footer) {
    const int columns = count <= 4 ? 1 : 2;
    const int rows = (count + columns - 1) / columns;
    return {count, columns, rows, width / columns, rows ? (height - top - footer) / rows : 0, top};
  }

  int x(int index) const { return (index % columns) * cellWidth; }
  int y(int index) const { return top + (index / columns) * cellHeight; }
  int indexAt(int x, int y) const {
    if (!rows || x < 0 || x >= width || y < top || y >= top + rows * cellHeight) return -1;
    const int index = (y - top) / cellHeight * columns + x / cellWidth;
    return index < count ? index : -1;
  }
};

inline void orderQuotes(const int* ranks, int count, int* order) {
  for (int i = 0; i < count; ++i) order[i] = i;
  std::sort(order, order + count, [ranks](int a, int b) {
    return ranks[a] == ranks[b] ? a < b : ranks[a] < ranks[b];
  });
}

inline bool tappedViewSwitch(int x, int y, int header) {
  return y >= 0 && y < header && x >= switchLeft && x < switchRight;
}
}
