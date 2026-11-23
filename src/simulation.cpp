#include "simulation.hpp"

#include <utility>

namespace celllab {
namespace {

constexpr std::array<std::pair<int, int>, 8> neighborOffsets{{
    {-1, -1}, {0, -1}, {1, -1}, {-1, 0},
    {1, 0}, {-1, 1}, {0, 1}, {1, 1}
}};

bool inside(int x, int y) {
    return x >= 0 && x < Board::columns && y >= 0 && y < Board::rows;
}

std::size_t index(int x, int y) {
    return static_cast<std::size_t>(y * Board::columns + x);
}

}

StateId Board::at(int x, int y) const {
    return inside(x, y) ? cells_[index(x, y)] : StateId{};
}

void Board::paint(int x, int y, StateId state) {
    if (inside(x, y)) {
        cells_[index(x, y)] = state;
    }
}

void Board::clear() {
    cells_.fill(0);
    generation_ = 0;
}

int Board::countNeighbors(int x, int y, StateId state) const {
    int count = 0;
    for (const auto& [dx, dy] : neighborOffsets) {
        const int neighborX = x + dx;
        const int neighborY = y + dy;
        if (inside(neighborX, neighborY) && at(neighborX, neighborY) == state) {
            ++count;
        }
    }
    return count;
}

void Board::step(const std::vector<Rule>& rules) {
    // Read the old board while writing the next generation.
    auto nextCells = cells_;
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < columns; ++x) {
            const auto current = at(x, y);
            for (const auto& rule : rules) {
                if (rule.from != current) {
                    continue;
                }
                if (!rule.unconditional) {
                    const auto count = countNeighbors(x, y, rule.count.state);
                    if (count < rule.count.minimum || count > rule.count.maximum) {
                        continue;
                    }
                }
                nextCells[index(x, y)] = rule.to;
                break;
            }
        }
    }
    cells_ = nextCells;
    ++generation_;
}

std::size_t Board::generation() const {
    return generation_;
}

}
