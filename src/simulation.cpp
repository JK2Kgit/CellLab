module celllab.simulation;

import std;

namespace celllab {
namespace {

constexpr std::array<std::pair<int, int>, maxNeighbors> neighborOffsets{{
    {-1, -1}, {0, -1}, {1, -1}, {-1, 0},
    {1, 0}, {-1, 1}, {0, 1}, {1, 1}
}};

constexpr bool inside(int x, int y) {
    return x >= 0 && x < Board::columns && y >= 0 && y < Board::rows;
}

constexpr std::size_t index(int x, int y) {
    return static_cast<std::size_t>(y * Board::columns + x);
}

static_assert(index(Board::columns - 1, Board::rows - 1) == Board::columns * Board::rows - 1);

}

std::optional<StateId> Board::at(int x, int y) const {
    if (!inside(x, y)) {
        return std::nullopt;
    }
    return cells_[index(x, y)];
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
        if (at(neighborX, neighborY) == state) {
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
            const auto current = at(x, y).value();
            for (const auto& rule : rules) {
                if (rule.from != current) {
                    continue;
                }
                const bool matches = std::visit([&](const auto& condition) {
                    if constexpr (std::same_as<decltype(condition), const Unconditional&>) {
                        return true;
                    } else {
                        const int count = countNeighbors(x, y, condition.state);
                        return count >= condition.minimum && count <= condition.maximum;
                    }
                }, rule.condition);
                if (!matches) {
                    continue;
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
