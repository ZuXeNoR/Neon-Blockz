#pragma once

#include <algorithm>
#include <array>
#include <random>
#include <sstream>
#include <string>

namespace tetris {
constexpr int columns = 10;
constexpr int rows = 20;
struct Cell { int x, y; };
using Shape = std::array<Cell, 4>;
inline constexpr std::array<Shape, 7> shapes{{
    {{{0,1}, {1,1}, {2,1}, {3,1}}},
    {{{1,0}, {2,0}, {1,1}, {2,1}}},
    {{{1,0}, {0,1}, {1,1}, {2,1}}},
    {{{1,0}, {2,0}, {0,1}, {1,1}}},
    {{{0,0}, {1,0}, {1,1}, {2,1}}},
    {{{0,0}, {0,1}, {1,1}, {2,1}}},
    {{{2,0}, {0,1}, {1,1}, {2,1}}}
}};

struct Piece {
    int kind = 0, x = 3, y = 0;
    Shape cells = shapes[0];
};

class Game {
public:
    std::array<std::array<int, columns>, rows> board{};
    Piece active;
    std::array<int, 3> next{};
    int held = -1, score = 0, lines = 0, lastClear = 0;
    bool over = false, holdUsed = false;

    explicit Game(unsigned seed = std::random_device{}()) : random(seed) { reset(); }

    std::string serialize() const {
        std::ostringstream output;
        output << 1 << ' ' << score << ' ' << lines << ' ' << lastClear << ' '
               << over << ' ' << holdUsed << ' ' << held;
        for (const auto& row : board)
            for (int cell : row) output << ' ' << cell;
        output << ' ' << active.kind << ' ' << active.x << ' ' << active.y;
        for (auto cell : active.cells) output << ' ' << cell.x << ' ' << cell.y;
        for (int kind : next) output << ' ' << kind;
        output << ' ' << bagIndex;
        for (int kind : bag) output << ' ' << kind;
        output << ' ' << random;
        return output.str();
    }

    bool restore(const std::string& state) {
        std::istringstream input(state);
        Game candidate = *this;
        int version, savedOver, savedHoldUsed;
        if (!(input >> version >> candidate.score >> candidate.lines >> candidate.lastClear
              >> savedOver >> savedHoldUsed >> candidate.held) || version != 1)
            return false;
        candidate.over = savedOver != 0;
        candidate.holdUsed = savedHoldUsed != 0;
        for (auto& row : candidate.board)
            for (int& cell : row)
                if (!(input >> cell) || cell < 0 || cell > 7) return false;
        if (!(input >> candidate.active.kind >> candidate.active.x >> candidate.active.y) ||
            candidate.active.kind < 0 || candidate.active.kind >= static_cast<int>(shapes.size()))
            return false;
        for (auto& cell : candidate.active.cells)
            if (!(input >> cell.x >> cell.y) || cell.x < 0 || cell.x > 3 || cell.y < 0 || cell.y > 3)
                return false;
        for (int& kind : candidate.next)
            if (!(input >> kind) || kind < 0 || kind >= static_cast<int>(shapes.size()))
                return false;
        if (!(input >> candidate.bagIndex) || candidate.bagIndex < 0 || candidate.bagIndex > 7)
            return false;
        std::array<bool, 7> seen{};
        for (int& kind : candidate.bag) {
            if (!(input >> kind) || kind < 0 || kind >= static_cast<int>(shapes.size()) || seen[kind])
                return false;
            seen[kind] = true;
        }
        if (!(input >> candidate.random) || candidate.score < 0 || candidate.lines < 0 ||
            candidate.lastClear < 0 || candidate.lastClear > 4 ||
            (savedOver != 0 && savedOver != 1) || (savedHoldUsed != 0 && savedHoldUsed != 1) ||
            candidate.held < -1 || candidate.held >= static_cast<int>(shapes.size()) ||
            candidate.active.x < -4 || candidate.active.x > columns ||
            candidate.active.y < -4 || candidate.active.y >= rows)
            return false;
        input >> std::ws;
        if (!input.eof()) return false;
        *this = candidate;
        return true;
    }

    void reset() {
        board = {};
        held = -1;
        score = lines = lastClear = 0;
        over = holdUsed = false;
        bagIndex = 7;
        for (auto& kind : next) kind = draw();
        spawnNext();
    }

    int level() const { return lines / 10 + 1; }
    float fallInterval() const { return std::max(0.065f, 0.8f - (level() - 1) * 0.065f); }

    bool fits(const Piece& piece) const {
        for (auto cell : piece.cells) {
            const int x = piece.x + cell.x, y = piece.y + cell.y;
            if (x < 0 || x >= columns || y >= rows) return false;
            if (y >= 0 && board[y][x] != 0) return false;
        }
        return true;
    }

    bool move(int dx, int dy) {
        if (over) return false;
        Piece candidate = active;
        candidate.x += dx;
        candidate.y += dy;
        if (!fits(candidate)) return false;
        active = candidate;
        return true;
    }

    bool rotate(bool clockwise) {
        if (over || active.kind == 1) return false;
        Piece rotated = active;
        const int edge = active.kind == 0 ? 3 : 2;
        for (auto& cell : rotated.cells)
            cell = clockwise ? Cell{edge - cell.y, cell.x} : Cell{cell.y, edge - cell.x};
        // Small wall and floor kicks keep rotation forgiving near the stack.
        for (Cell kick : {Cell{0,0}, Cell{-1,0}, Cell{1,0}, Cell{-2,0}, Cell{2,0}, Cell{0,-1}, Cell{0,-2}}) {
            Piece candidate = rotated;
            candidate.x += kick.x;
            candidate.y += kick.y;
            if (fits(candidate)) { active = candidate; return true; }
        }
        return false;
    }

    Piece ghost() const {
        Piece result = active;
        while (true) {
            Piece below = result;
            ++below.y;
            if (!fits(below)) return result;
            result = below;
        }
    }

    void hardDrop() {
        if (over) return;
        Piece landing = ghost();
        score += 2 * (landing.y - active.y);
        active = landing;
        lock();
    }

    void hold() {
        if (over || holdUsed) return;
        const int kind = active.kind;
        if (held < 0) spawnNext();
        else spawn(held);
        held = kind;
        holdUsed = true;
    }

    void lock() {
        if (over) return;
        for (auto cell : active.cells)
            if (active.y + cell.y < 0) { over = true; return; }
        for (auto cell : active.cells)
            board[active.y + cell.y][active.x + cell.x] = active.kind + 1;
        const int oldLevel = level();
        lastClear = clearLines();
        constexpr int points[] = {0, 100, 300, 500, 800};
        score += points[lastClear] * oldLevel;
        lines += lastClear;
        holdUsed = false;
        spawnNext();
    }

    int clearLines() {
        int destination = rows - 1, cleared = 0;
        for (int y = rows - 1; y >= 0; --y) {
            if (std::all_of(board[y].begin(), board[y].end(), [](int value) { return value != 0; })) ++cleared;
            else board[destination--] = board[y];
        }
        while (destination >= 0) board[destination--].fill(0);
        return cleared;
    }

private:
    std::mt19937 random;
    std::array<int, 7> bag{{0,1,2,3,4,5,6}};
    int bagIndex = 7;

    int draw() {
        if (bagIndex == 7) {
            std::shuffle(bag.begin(), bag.end(), random);
            bagIndex = 0;
        }
        return bag[bagIndex++];
    }

    void spawn(int kind) {
        active = {kind, 3, 0, shapes[kind]};
        over = !fits(active);
    }

    void spawnNext() {
        spawn(next[0]);
        next[0] = next[1];
        next[1] = next[2];
        next[2] = draw();
    }
};
} // namespace tetris
