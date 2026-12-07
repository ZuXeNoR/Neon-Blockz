#include "game.hpp"
#include <cstdlib>
#include <iostream>

void check(bool condition, const char* message) {
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(1); }
}

int main() {
    tetris::Game game(42);
    check(game.fits(game.active), "spawn is legal");
    while (game.move(-1, 0)) {}
    check(!game.move(-1, 0), "left wall blocks movement");
    check(game.fits(game.active), "failed movement preserves piece");
    auto ghost = game.ghost();
    check(game.fits(ghost), "ghost is legal");
    ++ghost.y;
    check(!game.fits(ghost), "ghost lands on floor");
    const int original = game.active.kind;
    game.hold();
    check(game.held == original, "hold stores active piece");
    const int replacement = game.active.kind;
    game.hold();
    check(game.active.kind == replacement, "hold allowed once per piece");
    game.hardDrop();
    check(!game.holdUsed && game.score > 0, "hard drop scores and restores hold");
    const std::string saved = game.serialize();
    tetris::Game restored(7);
    check(restored.restore(saved), "saved game restores");
    check(restored.serialize() == saved, "restored game preserves its full state");
    restored.hardDrop();
    game.hardDrop();
    check(restored.serialize() == game.serialize(), "restored game continues with the same piece sequence");
    const std::string beforeInvalidRestore = restored.serialize();
    check(!restored.restore("invalid save data"), "invalid save data is rejected");
    check(restored.serialize() == beforeInvalidRestore, "invalid save data leaves the game unchanged");
    game.board = {};
    game.board[19].fill(1);
    game.board[18].fill(2);
    game.board[17][4] = 3;
    check(game.clearLines() == 2, "adjacent rows clear together");
    check(game.board[19][4] == 3 && game.board[0][4] == 0, "stack compacts after clear");
    game.reset();
    game.active = {0, 3, 0, tetris::shapes[0]};
    for (int i = 0; i < 4; ++i) check(game.rotate(true), "rotation succeeds");
    for (int i = 0; i < 4; ++i)
        check(game.active.cells[i].x == tetris::shapes[0][i].x &&
              game.active.cells[i].y == tetris::shapes[0][i].y, "four turns restore shape");
    game.board = {};
    game.board[19].fill(1);
    for (int x = 3; x <= 6; ++x) game.board[19][x] = 0;
    game.hardDrop();
    check(game.lastClear == 1 && game.lines == 1 && game.score >= 100, "locking clears and scores a line");
    game.reset();
    for (auto& row : game.board) row.fill(1);
    game.hold();
    check(game.over, "blocked spawn ends game");
    game.reset();
    check(!game.over && game.score == 0 && game.held == -1, "restart clears state");
    std::array<bool, 7> seen{};
    for (int i = 0; i < 7; ++i) {
        check(!seen[game.active.kind], "bag contains every piece exactly once");
        seen[game.active.kind] = true;
        game.hardDrop();
        game.board = {};
    }
    std::cout << "All game rule checks passed.\n";
}
