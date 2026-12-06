#include "game.hpp"
#include <SFML/Graphics.hpp>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace {
constexpr float width = 960, height = 820, tile = 30, boardX = 330, boardY = 140;
const sf::Color cyan(60, 235, 255), pink(255, 65, 174), muted(132, 149, 181);
const std::array<sf::Color, 7> colors{{cyan, {255,215,80}, {182,106,255},
    {87,245,165}, pink, {88,139,255}, {255,155,77}}};

sf::Color alpha(sf::Color color, int opacity) {
    color.a = static_cast<sf::Uint8>(std::clamp(opacity, 0, 255));
    return color;
}

class Screen {
public:
    sf::RenderWindow window{sf::VideoMode(960, 820), "NEON / TETRIS", sf::Style::Titlebar | sf::Style::Close};
    sf::Font font;

    bool loadFont(const char* supplied) {
        if (supplied) return font.loadFromFile(supplied);
        for (const char* path : {"/System/Library/Fonts/Supplemental/Arial.ttf",
             "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "C:/Windows/Fonts/arial.ttf"})
            if (font.loadFromFile(path)) return true;
        return false;
    }

    void box(float x, float y, float w, float h, sf::Color fill, sf::Color border = sf::Color::Transparent) {
        sf::RectangleShape rectangle({w, h});
        rectangle.setPosition(x, y);
        rectangle.setFillColor(fill);
        rectangle.setOutlineColor(border);
        rectangle.setOutlineThickness(1);
        window.draw(rectangle);
    }

    void text(const std::string& value, float x, float y, unsigned size, sf::Color color = sf::Color::White) {
        sf::Text label(value, font, size);
        label.setPosition(x, y);
        label.setFillColor(color);
        window.draw(label);
    }

    void block(float x, float y, float size, sf::Color color, bool ghost = false) {
        if (ghost) {
            box(x + 3, y + 3, size - 6, size - 6, alpha(color, 12), alpha(color, 105));
            return;
        }
        for (int glow = 3; glow > 0; --glow)
            box(x + 2 - glow * 2, y + 2 - glow * 2, size - 4 + glow * 4,
                size - 4 + glow * 4, alpha(color, 9));
        box(x + 2, y + 2, size - 4, size - 4, alpha(color, 185), color);
        box(x + 5, y + 5, size - 10, 2, alpha(sf::Color::White, 150));
        box(x + 5, y + 8, 2, size - 14, alpha(sf::Color::White, 40));
    }

    void preview(int kind, float x, float y, float size = 24) {
        if (kind < 0) return;
        for (auto cell : tetris::shapes[kind]) block(x + cell.x * size, y + cell.y * size, size, colors[kind]);
    }

    void piece(const tetris::Piece& piece, bool ghost = false) {
        for (auto cell : piece.cells) {
            const int y = piece.y + cell.y;
            if (y >= 0) block(boardX + (piece.x + cell.x) * tile, boardY + y * tile,
                              tile, colors[piece.kind], ghost);
        }
    }
};

struct Spark { sf::Vector2f position, velocity; float life; sf::Color color; };
}

int main(int argc, char** argv) {
    Screen screen;
    if (!screen.loadFont(argc > 1 ? argv[1] : nullptr)) {
        std::cerr << "No font found. Run neon_tetris /path/to/font.ttf\n";
        return 1;
    }
    screen.window.setVerticalSyncEnabled(true);
    screen.window.setKeyRepeatEnabled(false);
    tetris::Game game;
    sf::Clock clock;
    bool started = false, paused = false;
    float gravity = 0, grounded = 0, repeat = 0, elapsed = 0, flash = 0;
    int direction = 0, best = 0, lockResets = 0;
    std::vector<Spark> sparks;
    std::mt19937 random(std::random_device{}());

    auto resetTimers = [&] { gravity = grounded = repeat = 0; direction = 0; lockResets = 0; };
    auto celebrate = [&] {
        best = std::max(best, game.score);
        if (!game.lastClear) return;
        flash = 0.8f;
        std::uniform_real_distribution<float> horizontal(-130, 130), vertical(-230, -60), location(0, 300);
        for (int i = 0; i < 60; ++i)
            sparks.push_back({{boardX + location(random), boardY + 590},
                              {horizontal(random), vertical(random)}, 1.0f, i % 2 ? cyan : pink});
    };

    while (screen.window.isOpen()) {
        const float dt = std::min(clock.restart().asSeconds(), 0.05f);
        elapsed += dt;
        sf::Event event{};
        while (screen.window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) screen.window.close();
            if (event.type == sf::Event::LostFocus && started && !game.over) paused = true;
            if (event.type != sf::Event::KeyPressed) continue;
            const auto key = event.key.code;
            if (key == sf::Keyboard::Enter && (!started || game.over)) {
                game.reset(); started = true; paused = false; resetTimers(); sparks.clear(); flash = 0;
                continue;
            }
            if ((key == sf::Keyboard::P || key == sf::Keyboard::Escape) && started && !game.over) {
                paused = !paused; direction = 0; repeat = 0;
                continue;
            }
            if (key == sf::Keyboard::R && game.over) {
                game.reset(); paused = false; resetTimers(); sparks.clear(); flash = 0;
            }
            if (!started || paused || game.over) continue;
            bool adjusted = false;
            if (key == sf::Keyboard::Left || key == sf::Keyboard::Right) {
                direction = key == sf::Keyboard::Left ? -1 : 1;
                adjusted = game.move(direction, 0); repeat = -0.15f;
            }
            if (key == sf::Keyboard::Up || key == sf::Keyboard::X) adjusted = game.rotate(true);
            if (key == sf::Keyboard::Z) adjusted = game.rotate(false);
            if (adjusted && grounded > 0 && lockResets < 15) { grounded = 0; ++lockResets; }
            if (key == sf::Keyboard::Space) { game.hardDrop(); celebrate(); resetTimers(); }
            if (key == sf::Keyboard::C && !game.holdUsed) { game.hold(); resetTimers(); }
        }

        if (started && !paused && !game.over) {
            const bool left = sf::Keyboard::isKeyPressed(sf::Keyboard::Left);
            const bool right = sf::Keyboard::isKeyPressed(sf::Keyboard::Right);
            const int heldDirection = left == right ? 0 : (left ? -1 : 1);
            if (heldDirection != direction) { direction = heldDirection; repeat = -0.15f; }
            if (direction) {
                repeat += dt;
                while (repeat >= 0.045f) {
                    const bool moved = game.move(direction, 0);
                    if (moved && grounded > 0 && lockResets < 15) { grounded = 0; ++lockResets; }
                    repeat -= 0.045f;
                }
            }
            const bool soft = sf::Keyboard::isKeyPressed(sf::Keyboard::Down);
            gravity += dt;
            const float interval = soft ? 0.035f : game.fallInterval();
            while (gravity >= interval) {
                if (game.move(0, 1)) { grounded = 0; if (soft) ++game.score; }
                gravity -= interval;
            }
            auto below = game.active;
            ++below.y;
            if (!game.fits(below)) {
                grounded += dt;
                if (grounded >= 0.45f) { game.lock(); celebrate(); resetTimers(); }
            } else grounded = 0;
        }
        if (!paused) {
            flash = std::max(0.f, flash - dt);
            for (auto& spark : sparks) {
                spark.life -= dt;
                spark.velocity.y += 350 * dt;
                spark.position += spark.velocity * dt;
            }
            sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) { return s.life <= 0; }), sparks.end());
        }

        screen.window.clear({8, 10, 23});
        for (int x = 0; x < 960; x += 40) screen.box(static_cast<float>(x), 0, 1, height, {16, 22, 40});
        for (int y = 0; y < 820; y += 40) screen.box(0, static_cast<float>(y), width, 1, {16, 22, 40});
        screen.text("N E O N", 60, 34, 42, cyan);
        screen.text("/  T E T R I S", 266, 47, 26);
        screen.text("DROP INTO THE AFTERGLOW", 62, 91, 12, muted);
        screen.text("01  /  ENDLESS ARCADE", 701, 64, 12, pink);
        screen.box(60, 116, 840, 1, {43, 53, 79});

        screen.box(60, 140, 230, 133, {13, 18, 35}, {40, 53, 76});
        screen.text("HOLD", 80, 157, 13, muted);
        screen.text("[C]", 246, 157, 13, game.holdUsed ? muted : cyan);
        screen.preview(game.held, 124, 199);
        if (game.held < 0) screen.text("EMPTY", 133, 218, 13, muted);
        screen.box(60, 293, 230, 200, {13, 18, 35}, {40, 53, 76});
        screen.text("SCORE", 80, 311, 13, muted);
        screen.text(std::to_string(game.score), 78, 334, 38, cyan);
        screen.text("SESSION BEST", 80, 411, 12, muted);
        screen.text(std::to_string(std::max(best, game.score)), 80, 434, 24);
        screen.text("THE CONTROLS", 70, 530, 13, pink);
        const std::array<std::string, 7> controls{{"LEFT / RIGHT    Move", "UP / X    Rotate right", "Z    Rotate left", "DOWN    Soft drop", "SPACE    Hard drop", "C    Hold piece", "P / ESC    Pause"}};
        for (std::size_t i = 0; i < controls.size(); ++i)
            screen.text(controls[i], 70, 563 + static_cast<float>(i) * 24, 13, muted);

        for (int glow = 5; glow > 0; --glow)
            screen.box(boardX - glow * 3, boardY - glow * 3, 300 + glow * 6, 600 + glow * 6,
                       sf::Color::Transparent, alpha(cyan, 7));
        screen.box(boardX - 1, boardY - 1, 302, 602, {7, 12, 25}, alpha(cyan, 120));
        for (int y = 0; y < tetris::rows; ++y)
            for (int x = 0; x < tetris::columns; ++x) {
                screen.box(boardX + x * tile + 1, boardY + y * tile + 1, tile - 2, tile - 2, {13, 20, 36});
                if (game.board[y][x]) screen.block(boardX + x * tile, boardY + y * tile, tile, colors[game.board[y][x] - 1]);
            }
        if (started && !game.over) { screen.piece(game.ghost(), true); screen.piece(game.active); }

        screen.box(670, 140, 230, 298, {13, 18, 35}, {40, 53, 76});
        screen.text("UP NEXT", 690, 157, 13, muted);
        for (int i = 0; i < 3; ++i) screen.preview(game.next[i], 734, 202 + i * 76);
        screen.box(670, 458, 230, 144, {13, 18, 35}, {40, 53, 76});
        screen.text("LEVEL", 690, 478, 12, muted);
        screen.text(std::to_string(game.level()), 690, 499, 30, pink);
        screen.text("LINES", 801, 478, 12, muted);
        screen.text(std::to_string(game.lines), 801, 499, 30);
        screen.box(690, 561, 188, 4, {31, 38, 60});
        screen.box(690, 561, 188 * (game.lines % 10) / 10.f, 4, pink);
        screen.text("10 LINES / NEXT LEVEL", 690, 577, 10, muted);
        screen.text("FIND YOUR FLOW.", 682, 658, 15, cyan);
        screen.text("BUILD. BREAK. REPEAT.", 682, 685, 11, muted);
        screen.text("C++ / SFML", 60, 777, 11, muted);
        screen.text("GHOST ON  /  STAY IN CONTROL", 350, 777, 11, muted);
        screen.box(881, 781, 6, 6, alpha(cyan, 170 + static_cast<int>(60 * std::sin(elapsed * 2))));

        for (const auto& spark : sparks)
            screen.box(spark.position.x, spark.position.y, 3, 3, alpha(spark.color, static_cast<int>(spark.life * 255)));
        if (flash > 0) {
            const char* messages[] = {"", "SINGLE", "DOUBLE", "TRIPLE", "TETRIS!"};
            screen.text(messages[game.lastClear], 421, 103, 18, alpha(pink, static_cast<int>(flash * 318)));
        }
        if (!started || paused || game.over) {
            screen.box(boardX, boardY, 300, 600, {7, 10, 24, 228});
            screen.box(350, 343, 260, 173, {14, 22, 41}, game.over ? pink : cyan);
            screen.text(game.over ? "GAME OVER" : paused ? "PAUSED" : "READY?", 377, 364, 28, game.over ? pink : cyan);
            screen.text(game.over ? "One more run." : paused ? "Take a breath." : "Make room for the glow.", 377, 414, 15, muted);
            screen.text(paused ? "P / ESC TO RESUME" : "ENTER TO PLAY", 377, 469, 15);
        }
        screen.window.display();
    }
}
