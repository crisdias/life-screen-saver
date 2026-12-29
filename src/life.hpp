#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

namespace life {

enum class Rule { Conway, Immigration, HighLife, Brain };

} // namespace life

#include "scenes.hpp"

namespace life {
struct Cell {
    int age = 0;
    int trail = 0;
    int team = 0;
};

class World {
public:
    World(int width, int height, Rule rule, unsigned seed, Scene scene = Scene::Count)
        : width_(width), height_(height), rule_(rule), scene_(scene), random_(seed),
          cells_(area(width, height)), next_(cells_.size()) {
        reset();
    }

    const Cell& at(int x, int y) const {
        return cells_[index(wrap(x, width_), wrap(y, height_))];
    }

    int population() const { return population_; }

    void reset() {
        std::fill(cells_.begin(), cells_.end(), Cell{});
        population_ = 0;
        clearHistory();

        if (scene_ != Scene::Count && std::min(width_, height_) >= 8) {
            seedScene(scene_, width_, height_, rule_, random_,
                      [this](int x, int y, int team) { add(x, y, team); });
        } else if (std::min(width_, height_) < 6) {
            for (int y = 0; y < height_; ++y) {
                for (int x = 0; x < width_; ++x) {
                    if (randomInt(4) == 0) {
                        add(x, y, randomInt(2));
                    }
                }
            }
        } else {
            const int count = std::clamp(static_cast<int>(cells_.size() / 160), 4, 240);
            for (int i = 0; i < count; ++i) {
                plant(randomInt(width_), randomInt(height_), (i / 4 + i) % 2, i % 4);
            }
        }
        if (population_ == 0) {
            add(randomInt(width_), randomInt(height_), 0);
        }
    }

    // Click to launch a ship, a replicator, or a small competing colony.
    void launch(int x, int y, int team) {
        if (rule_ == Rule::Brain) stamp(BrainShip, x, y, team);
        else if (rule_ == Rule::HighLife) stamp(Replicator, x, y, team);
        else if (rule_ == Rule::Immigration) stamp(Pentomino, x, y, team);
        else stamp(Glider, x, y, team);
        clearHistory();
    }

    void step() {
        int occupied = 0;
        std::uint64_t signature = 14695981039346656037ULL;
        for (int y = 0; y < height_; ++y) {
            const auto north = index(0, y == 0 ? height_ - 1 : y - 1);
            const auto center = index(0, y);
            const auto south = index(0, y + 1 == height_ ? 0 : y + 1);
            for (int x = 0; x < width_; ++x) {
                const int west = x == 0 ? width_ - 1 : x - 1;
                const int east = x + 1 == width_ ? 0 : x + 1;
                int neighbors = 0;
                int teamOne = 0;
                for (auto position : {north + west, north + x, north + east,
                                      center + west, center + east,
                                      south + west, south + x, south + east}) {
                    if (cells_[position].age > 0) {
                        ++neighbors;
                        teamOne += cells_[position].team;
                    }
                }

                const auto position = center + x;
                const Cell cell = evolve(cells_[position], neighbors, teamOne);
                next_[position] = cell;
                occupied += cell.age > 0;
                signature ^= ruleState(cell);
                signature *= 1099511628211ULL;
            }
        }
        cells_.swap(next_);
        population_ = occupied;

        if (population_ == 0) {
            reset();
        } else if (repeats(signature)) {
            introducePattern();
            clearHistory();
        }
    }

private:
    struct Point { int x; int y; };

    static constexpr int TrailLength = 6;
    static constexpr int RepeatLimit = 18;
    inline static constexpr Point Glider[] = {{1, 0}, {2, 1}, {0, 2}, {1, 2}, {2, 2}};
    inline static constexpr Point Pentomino[] = {{1, 0}, {2, 0}, {0, 1}, {1, 1}, {1, 2}};
    inline static constexpr Point Acorn[] = {{1, 0}, {3, 1}, {0, 2}, {1, 2}, {4, 2}, {5, 2}, {6, 2}};
    inline static constexpr Point Replicator[] = {
        {2, 0}, {3, 0}, {4, 0}, {1, 1}, {4, 1}, {0, 2}, {4, 2},
        {0, 3}, {3, 3}, {0, 4}, {1, 4}, {2, 4}
    };
    inline static constexpr Point BrainShip[] = {{0, 0}, {0, 1}, {2, 0}};

    static std::size_t area(int width, int height) {
        if (width <= 0 || height <= 0 || width > std::numeric_limits<int>::max() / height) {
            throw std::invalid_argument("invalid Life grid dimensions");
        }
        return static_cast<std::size_t>(width) * height;
    }

    static int wrap(int value, int bound) {
        const int remainder = value % bound;
        return remainder < 0 ? remainder + bound : remainder;
    }

    std::size_t index(int x, int y) const {
        return static_cast<std::size_t>(y) * width_ + x;
    }

    int randomInt(int bound) {
        return std::uniform_int_distribution<int>(0, bound - 1)(random_);
    }

    Cell evolve(const Cell& current, int neighbors, int teamOne) const {
        if (current.age > 0) {
            if (rule_ != Rule::Brain && (neighbors == 2 || neighbors == 3)) {
                const int age = current.age;
                return {age + (age < std::numeric_limits<int>::max()), 0, current.team};
            }
            return {0, TrailLength, current.team};
        }

        if (rule_ == Rule::Brain) {
            // The first afterglow frame is refractory. The rest is only visual.
            if (current.trail != TrailLength && neighbors == 2) {
                return {1, 0, 0};
            }
        } else if (neighbors == 3 || (rule_ == Rule::HighLife && neighbors == 6)) {
            return {1, 0, rule_ == Rule::Immigration && teamOne >= 2 ? 1 : 0};
        }
        return {0, std::max(0, current.trail - 1), current.team};
    }

    unsigned ruleState(const Cell& cell) const {
        if (cell.age > 0) {
            return 1 + cell.team;
        }
        return rule_ == Rule::Brain && cell.trail == TrailLength ? 3 : 0;
    }

    bool repeats(std::uint64_t signature) {
        const auto end = history_.begin() + historySize_;
        if (std::find(history_.begin(), end, signature) == end) {
            consecutiveRepeats_ = 0;
        } else {
            ++consecutiveRepeats_;
        }
        history_[historyCursor_] = signature;
        historyCursor_ = (historyCursor_ + 1) % history_.size();
        historySize_ = std::min(historySize_ + 1, history_.size());
        return consecutiveRepeats_ >= RepeatLimit;
    }

    void clearHistory() {
        historySize_ = 0;
        historyCursor_ = 0;
        consecutiveRepeats_ = 0;
    }

    void add(int x, int y, int team) {
        Cell& cell = cells_[index(wrap(x, width_), wrap(y, height_))];
        if (cell.age == 0) {
            cell = {1, 0, rule_ == Rule::Immigration ? team : 0};
            ++population_;
        }
    }

    template <std::size_t Size>
    void stamp(const Point (&pattern)[Size], int x, int y, int team) {
        const int transform = randomInt(8);
        for (auto point : pattern) {
            if ((transform & 1) != 0) {
                std::swap(point.x, point.y);
            }
            if ((transform & 2) != 0) {
                point.x = -point.x;
            }
            if ((transform & 4) != 0) {
                point.y = -point.y;
            }
            add(x + point.x, y + point.y, team);
        }
    }

    void scatter(int x, int y, int team, int density) {
        for (int dy = -3; dy <= 3; ++dy) {
            for (int dx = -3; dx <= 3; ++dx) {
                if (randomInt(100) < density) {
                    add(x + dx, y + dy, team);
                }
            }
        }
    }

    void plant(int x, int y, int team, int motif) {
        switch (rule_) {
        case Rule::Brain:
            if (motif < 2) {
                stamp(BrainShip, x, y, team);
            } else {
                scatter(x, y, team, motif == 2 ? 20 : 35);
            }
            return;
        case Rule::HighLife:
            if (motif < 2) {
                stamp(Replicator, x, y, team);
                return;
            }
            break;
        case Rule::Conway:
        case Rule::Immigration:
            break;
        }

        switch (motif) {
        case 0: stamp(Pentomino, x, y, team); break;
        case 1: stamp(Acorn, x, y, team); break;
        case 2: stamp(Glider, x, y, team); break;
        case 3: scatter(x, y, team, 25); break;
        }
    }

    void introducePattern() {
        int x = 0;
        int y = 0;
        int lowest = 50;
        for (int attempt = 0; attempt < 12; ++attempt) {
            const int candidateX = randomInt(width_);
            const int candidateY = randomInt(height_);
            int occupied = 0;
            for (int dy = -3; dy <= 3; ++dy) {
                for (int dx = -3; dx <= 3; ++dx) {
                    occupied += at(candidateX + dx, candidateY + dy).age > 0;
                }
            }
            if (occupied < lowest) {
                x = candidateX;
                y = candidateY;
                lowest = occupied;
            }
            if (lowest == 0) {
                break;
            }
        }

        const int previousPopulation = population_;
        plant(x, y, randomInt(2), randomInt(3));
        if (population_ == previousPopulation) {
            reset();
        }
    }

    friend struct WorldTest;

    int width_;
    int height_;
    Rule rule_;
    Scene scene_;
    std::mt19937 random_;
    std::vector<Cell> cells_;
    std::vector<Cell> next_;
    int population_ = 0;
    std::array<std::uint64_t, 64> history_{};
    std::size_t historySize_ = 0;
    std::size_t historyCursor_ = 0;
    int consecutiveRepeats_ = 0;
};

} // namespace life
