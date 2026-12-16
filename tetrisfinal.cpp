#include <SFML/Graphics.hpp>

#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <random>
#include <string>

constexpr int BOARD_WIDTH = 10;
constexpr int BOARD_HEIGHT = 20;
constexpr float CELL_SIZE = 30.0f;
constexpr float BOARD_LEFT = 70.0f;
constexpr float BOARD_TOP = 55.0f;
constexpr unsigned WINDOW_WIDTH = 650;
constexpr unsigned WINDOW_HEIGHT = 700;

using Matrix = std::array<std::array<int, 4>, 4>;

enum class GameState
{
    Menu,
    Playing,
    Paused,
    GameOver
};

enum class Difficulty
{
    Easy,
    Medium,
    Hard
};

// Abstract base class: anything that can be drawn as a game object
// must provide its own draw() implementation.
class DrawableObject
{
public:
    virtual void draw(sf::RenderWindow& window,
                      float pixelX,
                      float pixelY,
                      float cellSize) const = 0;

    virtual ~DrawableObject() = default;
};

// Tetromino inherits from DrawableObject and overrides draw().
// This gives us inheritance, abstraction and runtime polymorphism.
class Tetromino : public DrawableObject
{
private:
    int type;
    int x;
    int y;
    Matrix cells;

    static Matrix makeShape(int shapeType)
    {
        Matrix shape{};

        // I
        if (shapeType == 0)
        {
            shape[1] = {1, 1, 1, 1};
        }
        // O
        else if (shapeType == 1)
        {
            shape[0] = {0, 1, 1, 0};
            shape[1] = {0, 1, 1, 0};
        }
        // T
        else if (shapeType == 2)
        {
            shape[0] = {0, 1, 0, 0};
            shape[1] = {1, 1, 1, 0};
        }
        // L
        else if (shapeType == 3)
        {
            shape[0] = {0, 0, 1, 0};
            shape[1] = {1, 1, 1, 0};
        }
        // J
        else if (shapeType == 4)
        {
            shape[0] = {1, 0, 0, 0};
            shape[1] = {1, 1, 1, 0};
        }
        // S
        else if (shapeType == 5)
        {
            shape[0] = {0, 1, 1, 0};
            shape[1] = {1, 1, 0, 0};
        }
        // Z
        else
        {
            shape[0] = {1, 1, 0, 0};
            shape[1] = {0, 1, 1, 0};
        }

        return shape;
    }

public:
    explicit Tetromino(int shapeType = 0)
        : type(shapeType), x(3), y(0), cells(makeShape(shapeType))
    {
    }

    int getX() const { return x; }
    int getY() const { return y; }
    int getType() const { return type; }

    int getCell(int row, int column) const
    {
        return cells[row][column];
    }

    void move(int dx, int dy)
    {
        x += dx;
        y += dy;
    }

    void rotateClockwise()
    {
        Matrix rotated{};

        for (int row = 0; row < 4; ++row)
        {
            for (int column = 0; column < 4; ++column)
            {
                rotated[column][3 - row] = cells[row][column];
            }
        }

        cells = rotated;
    }

    void draw(sf::RenderWindow& window,
              float pixelX,
              float pixelY,
              float cellSize) const override
    {
        static const std::array<sf::Color, 7> colors = {
            sf::Color(40, 210, 220),   // I - cyan
            sf::Color(245, 220, 55),   // O - yellow
            sf::Color(170, 75, 220),   // T - purple
            sf::Color(240, 145, 45),   // L - orange
            sf::Color(65, 105, 230),   // J - blue
            sf::Color(80, 205, 100),   // S - green
            sf::Color(225, 65, 75)     // Z - red
        };

        for (int row = 0; row < 4; ++row)
        {
            for (int column = 0; column < 4; ++column)
            {
                if (cells[row][column] == 1)
                {
                    sf::RectangleShape block({cellSize - 2.0f, cellSize - 2.0f});
                    block.setPosition({
                        pixelX + static_cast<float>(column) * cellSize,
                        pixelY + static_cast<float>(row) * cellSize
                    });
                    block.setFillColor(colors[type]);
                    block.setOutlineThickness(1.0f);
                    block.setOutlineColor(sf::Color(25, 30, 45));
                    window.draw(block);
                }
            }
        }
    }
};

// Board encapsulates the 10x20 game grid.
// Other classes cannot directly modify its private grid.
class Board
{
private:
    std::array<std::array<int, BOARD_WIDTH>, BOARD_HEIGHT> grid{};

public:
    Board()
    {
        reset();
    }

    void reset()
    {
        for (auto& row : grid)
            row.fill(-1);
    }

    bool canPlace(const Tetromino& piece) const
    {
        for (int row = 0; row < 4; ++row)
        {
            for (int column = 0; column < 4; ++column)
            {
                if (piece.getCell(row, column) == 0)
                    continue;

                const int boardX = piece.getX() + column;
                const int boardY = piece.getY() + row;

                if (boardX < 0 || boardX >= BOARD_WIDTH || boardY >= BOARD_HEIGHT)
                    return false;

                if (boardY >= 0 && grid[boardY][boardX] != -1)
                    return false;
            }
        }

        return true;
    }

    void lockPiece(const Tetromino& piece)
    {
        for (int row = 0; row < 4; ++row)
        {
            for (int column = 0; column < 4; ++column)
            {
                if (piece.getCell(row, column) == 1)
                {
                    const int boardX = piece.getX() + column;
                    const int boardY = piece.getY() + row;

                    if (boardY >= 0 && boardY < BOARD_HEIGHT &&
                        boardX >= 0 && boardX < BOARD_WIDTH)
                    {
                        grid[boardY][boardX] = piece.getType();
                    }
                }
            }
        }
    }

    int clearCompletedLines()
    {
        int cleared = 0;

        for (int row = BOARD_HEIGHT - 1; row >= 0; --row)
        {
            bool full = true;

            for (int column = 0; column < BOARD_WIDTH; ++column)
            {
                if (grid[row][column] == -1)
                {
                    full = false;
                    break;
                }
            }

            if (full)
            {
                ++cleared;

                for (int moveRow = row; moveRow > 0; --moveRow)
                    grid[moveRow] = grid[moveRow - 1];

                grid[0].fill(-1);
                ++row; // Check this row again after shifting.
            }
        }

        return cleared;
    }

    void draw(sf::RenderWindow& window) const
    {
        sf::RectangleShape boardBackground({
            BOARD_WIDTH * CELL_SIZE,
            BOARD_HEIGHT * CELL_SIZE
        });
        boardBackground.setPosition({BOARD_LEFT, BOARD_TOP});
        boardBackground.setFillColor(sf::Color(20, 25, 40));
        boardBackground.setOutlineThickness(3.0f);
        boardBackground.setOutlineColor(sf::Color(100, 115, 145));
        window.draw(boardBackground);

        static const std::array<sf::Color, 7> colors = {
            sf::Color(40, 210, 220),
            sf::Color(245, 220, 55),
            sf::Color(170, 75, 220),
            sf::Color(240, 145, 45),
            sf::Color(65, 105, 230),
            sf::Color(80, 205, 100),
            sf::Color(225, 65, 75)
        };

        for (int row = 0; row < BOARD_HEIGHT; ++row)
        {
            for (int column = 0; column < BOARD_WIDTH; ++column)
            {
                sf::RectangleShape cell({CELL_SIZE - 1.0f, CELL_SIZE - 1.0f});
                cell.setPosition({
                    BOARD_LEFT + column * CELL_SIZE,
                    BOARD_TOP + row * CELL_SIZE
                });

                if (grid[row][column] == -1)
                    cell.setFillColor(sf::Color(31, 38, 56));
                else
                    cell.setFillColor(colors[grid[row][column]]);

                cell.setOutlineThickness(0.5f);
                cell.setOutlineColor(sf::Color(48, 57, 78));
                window.draw(cell);
            }
        }
    }
};

// Handles score and persistent high-score file.
class ScoreManager
{
private:
    int score = 0;
    int lines = 0;
    int highScore = 0;
    const std::string fileName = "tetris_highscore.txt";

public:
    ScoreManager()
    {
        loadHighScore();
    }

    void reset()
    {
        score = 0;
        lines = 0;
    }

    void addClearedLines(int count)
    {
        if (count <= 0)
            return;

        // Standard line-clear scoring. The score is not multiplied by a level.
        const std::array<int, 5> points = {0, 100, 300, 500, 800};
        score += points[std::min(count, 4)];
        lines += count;

        if (score > highScore)
        {
            highScore = score;
            saveHighScore();
        }
    }

    int getScore() const { return score; }
    int getLines() const { return lines; }
    int getHighScore() const { return highScore; }

    void loadHighScore()
    {
        std::ifstream input(fileName);
        if (input)
            input >> highScore;
    }

    void saveHighScore() const
    {
        std::ofstream output(fileName);
        if (output)
            output << highScore;
    }
};

// Main class: controls the game loop, menu, input, rules and rendering.
class Game
{
private:
    sf::RenderWindow window;
    sf::Font font;

    Board board;
    ScoreManager scoreManager;

    Tetromino currentPiece;
    Tetromino nextPiece;

    GameState state = GameState::Menu;

    std::mt19937 randomEngine;
    std::uniform_int_distribution<int> shapeDistribution{0, 6};

    sf::Clock fallClock;
    float fallInterval = 0.75f;
    static constexpr float SOFT_DROP_INTERVAL = 0.05f;
    float lineFlashTime = 0.0f;
    bool showLineFlash = false;
    Difficulty difficulty = Difficulty::Easy;

    bool fontLoaded = false;

    int randomShape()
    {
        return shapeDistribution(randomEngine);
    }

    void drawText(const std::string& message,
                  unsigned int size,
                  float x,
                  float y,
                  sf::Color color = sf::Color::White)
    {
        sf::Text text(font, message, size);
        text.setFillColor(color);
        text.setPosition({x, y});
        window.draw(text);
    }

    float startingFallInterval() const
    {
        if (difficulty == Difficulty::Easy) return 1.00f;
        if (difficulty == Difficulty::Medium) return 0.75f;
        return 0.48f;
    }

    float speedStep() const
    {
        if (difficulty == Difficulty::Easy) return 0.035f;
        if (difficulty == Difficulty::Medium) return 0.055f;
        return 0.075f;
    }

    void startNewGame()
    {
        board.reset();
        scoreManager.reset();

        currentPiece = Tetromino(randomShape());
        nextPiece = Tetromino(randomShape());

        state = GameState::Playing;
        difficulty = Difficulty::Easy;
        fallInterval = startingFallInterval();
        lineFlashTime = 0.0f;
        showLineFlash = false;
        fallClock.restart();

        if (!board.canPlace(currentPiece))
        {
            state = GameState::GameOver;
        }
    }

    void spawnNextPiece()
    {
        currentPiece = nextPiece;
        nextPiece = Tetromino(randomShape());

        if (!board.canPlace(currentPiece))
        {
            state = GameState::GameOver;
        }
    }

    void lockCurrentPiece()
    {
        board.lockPiece(currentPiece);

        const int cleared = board.clearCompletedLines();
        if (cleared > 0)
        {
            showLineFlash = true;
            lineFlashTime = 0.18f;
        }
        scoreManager.addClearedLines(cleared);

        spawnNextPiece();
        fallClock.restart();
    }

    void tryMove(int dx, int dy)
    {
        Tetromino candidate = currentPiece;
        candidate.move(dx, dy);

        if (board.canPlace(candidate))
            currentPiece = candidate;
        else if (dy == 1)
            lockCurrentPiece();
    }

    void tryRotate()
    {
        Tetromino candidate = currentPiece;
        candidate.rotateClockwise();

        // Simple wall-kick attempts: try the original position, then
        // one cell left or right if the rotated piece does not fit.
        if (board.canPlace(candidate))
        {
            currentPiece = candidate;
            return;
        }

        Tetromino leftCandidate = candidate;
        leftCandidate.move(-1, 0);

        if (board.canPlace(leftCandidate))
        {
            currentPiece = leftCandidate;
            return;
        }

        Tetromino rightCandidate = candidate;
        rightCandidate.move(1, 0);

        if (board.canPlace(rightCandidate))
            currentPiece = rightCandidate;
    }

    void hardDrop()
    {
        while (true)
        {
            Tetromino candidate = currentPiece;
            candidate.move(0, 1);

            if (!board.canPlace(candidate))
                break;

            currentPiece = candidate;
        }

        lockCurrentPiece();
    }

    void handleKey(sf::Keyboard::Key key)
    {
        if (state == GameState::Menu)
        {
            if (key == sf::Keyboard::Key::Enter)
            {
                startNewGame();
            }
            else if (key == sf::Keyboard::Key::Escape)
            {
                window.close();
            }
            return;
        }

        if (state == GameState::GameOver)
        {
            if (key == sf::Keyboard::Key::Enter)
                startNewGame();
            else if (key == sf::Keyboard::Key::Escape)
                state = GameState::Menu;
            return;
        }

        if (key == sf::Keyboard::Key::Escape)
        {
            state = GameState::Menu;
            return;
        }

        if (state == GameState::Paused)
        {
            if (key == sf::Keyboard::Key::P)
            {
                state = GameState::Playing;
                fallClock.restart();
            }
            return;
        }

        if (key == sf::Keyboard::Key::P)
        {
            state = GameState::Paused;
        }
        else if (key == sf::Keyboard::Key::Left)
        {
            tryMove(-1, 0);
        }
        else if (key == sf::Keyboard::Key::Right)
        {
            tryMove(1, 0);
        }
        // Down is handled continuously in update(), so holding it keeps
        // the piece moving instead of relying on repeated key-press events.
        else if (key == sf::Keyboard::Key::Up || key == sf::Keyboard::Key::X)
        {
            tryRotate();
        }
        else if (key == sf::Keyboard::Key::Space)
            hardDrop();
    }

    void processEvents()
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
            else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                handleKey(keyPressed->code);
            }
        }
    }

    void update()
    {
        if (showLineFlash)
        {
            lineFlashTime -= 1.0f / 60.0f;
            if (lineFlashTime <= 0.0f)
                showLineFlash = false;
        }

        if (state != GameState::Playing)
            return;

        // Difficulty changes automatically as the player clears lines:
        // 0-4 lines = Easy, 5-9 = Medium, 10 or more = Hard.
        const int clearedLines = scoreManager.getLines();
        if (clearedLines >= 10)
            difficulty = Difficulty::Hard;
        else if (clearedLines >= 5)
            difficulty = Difficulty::Medium;
        else
            difficulty = Difficulty::Easy;

        // Falling speed keeps increasing every five cleared lines.
        const int speedSteps = clearedLines / 5;
        fallInterval = std::max(0.12f, startingFallInterval()
            - speedSteps * speedStep());

        const bool softDrop = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down);
        const float currentFallInterval = softDrop ? SOFT_DROP_INTERVAL : fallInterval;

        if (fallClock.getElapsedTime().asSeconds() >= currentFallInterval)
        {
            tryMove(0, 1);
            fallClock.restart();
        }
    }

    void drawSidePanel()
    {
        const float panelX = 405.0f;

        drawText("TETRIS", 34, panelX, 65, sf::Color(90, 220, 235));
        drawText("SCORE", 18, panelX, 145, sf::Color(170, 185, 210));
        drawText(std::to_string(scoreManager.getScore()), 25, panelX, 172);

        drawText("HIGH SCORE", 18, panelX, 225, sf::Color(170, 185, 210));
        drawText(std::to_string(scoreManager.getHighScore()), 23, panelX, 252);

        drawText("DIFFICULTY", 16, panelX, 305, sf::Color(170, 185, 210));
        const std::string difficultyName = difficulty == Difficulty::Easy ? "EASY" :
            (difficulty == Difficulty::Hard ? "HARD" : "MEDIUM");
        drawText(difficultyName, 19, panelX, 325, sf::Color(90, 220, 235));

        drawText("LINES", 18, panelX, 370, sf::Color(170, 185, 210));
        drawText(std::to_string(scoreManager.getLines()), 23, panelX, 397);

        drawText("NEXT", 18, panelX, 445, sf::Color(170, 185, 210));

        // Polymorphic call: a DrawableObject pointer refers to a Tetromino.
        // The overridden Tetromino::draw() is selected at runtime.
        const DrawableObject* preview = &nextPiece;
        preview->draw(window, panelX + 5.0f, 475.0f, 22.0f);

        drawText("CONTROLS", 16, panelX, 570, sf::Color(170, 185, 210));
        drawText("LEFT / RIGHT: Move", 13, panelX, 593);
        drawText("HOLD DOWN: Soft drop", 13, panelX, 612);
        drawText("UP / X: Rotate", 13, panelX, 631);
        drawText("SPACE: Hard drop  P: Pause", 11, panelX, 650);
    }

    void drawMenu()
    {
        drawText("TETRIS", 64, 205, 160, sf::Color(75, 220, 235));
        drawText("A CLASSIC BLOCK PUZZLE", 19, 165, 245, sf::Color(190, 205, 225));
        drawText("Press ENTER to start", 25, 190, 355);
        drawText("Arrange blocks and complete horizontal lines.", 16, 110, 430);
        drawText("Arrow keys: Move     UP / X: Rotate", 17, 140, 470);
        drawText("SPACE: Hard drop     P: Pause", 17, 160, 505);
        drawText("ESC: Exit game", 17, 205, 540);
        drawText("High score is saved automatically.", 15, 175, 600,
                 sf::Color(150, 170, 195));
    }

    void drawGame()
    {
        board.draw(window);

        if (showLineFlash)
        {
            sf::RectangleShape flash({BOARD_WIDTH * CELL_SIZE, BOARD_HEIGHT * CELL_SIZE});
            flash.setPosition({BOARD_LEFT, BOARD_TOP});
            flash.setFillColor(sf::Color(220, 245, 255, 35));
            window.draw(flash);
        }

        // The active piece is also drawn through the abstract base interface.
        const DrawableObject* active = &currentPiece;
        active->draw(window, BOARD_LEFT + currentPiece.getX() * CELL_SIZE,
                     BOARD_TOP + currentPiece.getY() * CELL_SIZE, CELL_SIZE);

        drawSidePanel();
    }

    void drawOverlay(const std::string& heading, const std::string& instruction)
    {
        sf::RectangleShape shade({WINDOW_WIDTH * 1.0f, WINDOW_HEIGHT * 1.0f});
        shade.setFillColor(sf::Color(0, 0, 0, 175));
        window.draw(shade);

        drawText(heading, 48, 190, 260, sf::Color(100, 220, 235));
        drawText(instruction, 20, 145, 345);
    }

    void render()
    {
        window.clear(sf::Color(12, 16, 29));

        if (state == GameState::Menu)
        {
            drawMenu();
        }
        else
        {
            drawGame();

            if (state == GameState::Paused)
                drawOverlay("PAUSED", "Press P to continue");
            else if (state == GameState::GameOver)
            {
                drawOverlay("GAME OVER", "ENTER: Play again     ESC: Menu");
                drawText("Final Score: " + std::to_string(scoreManager.getScore()),
                         20, 220, 415, sf::Color::White);
            }
        }

        window.display();
    }

public:
    Game()
        : window(sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}), "Tetris - OOP Project"),
          currentPiece(0),
          nextPiece(1),
          randomEngine(std::random_device{}())
    {
        // Initialize random pieces only after randomEngine has been constructed.
        currentPiece = Tetromino(randomShape());
        nextPiece = Tetromino(randomShape());

        window.setFramerateLimit(60);
        window.setKeyRepeatEnabled(false);

        // Default Windows font path. If this path is unavailable,
        // place arial.ttf beside the executable and the second attempt will work.
        fontLoaded = font.openFromFile("C:/Windows/Fonts/arial.ttf");

        if (!fontLoaded)
            fontLoaded = font.openFromFile("arial.ttf");

        if (!fontLoaded)
        {
            std::cerr << "Font not found. Put arial.ttf beside the executable.\n";
            window.close();
        }
    }

    void run()
    {
        while (window.isOpen())
        {
            processEvents();
            update();
            render();
        }

        scoreManager.saveHighScore();
    }
};

int main()
{
    Game tetris;
    tetris.run();
    return 0;
}
