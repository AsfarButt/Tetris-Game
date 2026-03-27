// Abdul Mohaimin Jahangir 2503631
// Asfar Butt 2503599

#include <chrono>
#include <random>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>
#include <cmath>

#include <SFML/Graphics.hpp>

#include "Headers/DrawText.hpp"
#include "Headers/Global.hpp"
#include "Headers/GetTetromino.hpp"
#include "Headers/GetWallKickData.hpp"
#include "Headers/Tetromino.hpp"
#include "Headers/HighScores.hpp"

int main()
{
    load_high_scores();

    // Initial Window Size (Base Level 1 / 10x20)
    // We define this as the FIXED window size. Larger grids will shrink blocks to fit here.
    unsigned char start_cols = 10;
    unsigned char start_rows = 20;
    
    // Dynamic block size: Starts at standard CELL_SIZE, but will shrink for larger grids
    float current_block_size = static_cast<float>(CELL_SIZE);

    // Fixed Window Size based on Level 1
    sf::RenderWindow window(
        sf::VideoMode(2 * CELL_SIZE * start_cols * SCREEN_RESIZE, CELL_SIZE * start_rows * SCREEN_RESIZE),
        "Tetris",
        sf::Style::Close
    );

    sf::Font font;
    if (!font.loadFromFile("coda.ttf")) {
        std::cerr << "Failed to load font\n";
        return -1;
    }

    // ================== GAME VARIABLES ==================
    bool game_over = false;
    bool game_started = false;
    bool show_high_scores = false;
    bool show_help = false;
    bool game_paused = false;
    bool show_level_selection = false;

    // Dynamic Grid Variables
    unsigned char current_grid_cols = start_cols;
    unsigned char current_grid_rows = start_rows;

    bool hard_drop_pressed = false;
    bool rotate_pressed = false;

    unsigned lag = 0;
    unsigned lines_cleared = 0;
    unsigned int score = 0;

    unsigned char current_fall_speed = START_FALL_SPEED;
    unsigned char fall_timer = 0;
    unsigned char move_timer = 0;
    unsigned char next_shape;
    unsigned char soft_drop_counter = 0;

    const unsigned char SOFT_DROP_SPEED = 3;

    unsigned short timer_seconds = 300;
    auto last_timer_update = std::chrono::steady_clock::now();
    std::vector<bool> blocked_rows;
    std::chrono::time_point<std::chrono::steady_clock> previous_time = std::chrono::steady_clock::now();
    std::random_device random_device;
    std::default_random_engine random_engine(random_device());

    std::vector<unsigned char> easy_tetrominos = {0, 1, 2, 3};
    std::vector<unsigned char> all_tetrominos = {0, 1, 2, 3, 4, 5, 6};
    bool visual_hard_mode = false;

    auto getRandomTetromino = [&]() -> unsigned char {
        if (visual_hard_mode) {
            std::uniform_int_distribution<unsigned short> dist(0, all_tetrominos.size() - 1);
            return all_tetrominos[dist(random_engine)];
        } else {
            std::uniform_int_distribution<unsigned short> dist(0, easy_tetrominos.size() - 1);
            return easy_tetrominos[dist(random_engine)];
        }
    };

    std::vector<std::vector<unsigned char>> matrix;
    Tetromino tetromino(0, matrix); 
    next_shape = getRandomTetromino();

    std::vector<sf::Color> cell_colors = {
        sf::Color(0, 0, 0),
        sf::Color(0, 219, 255),
        sf::Color(0, 36, 255),
        sf::Color(255, 146, 0),
        sf::Color(255, 219, 0),
        sf::Color(0, 219, 0),
        sf::Color(146, 0, 255),
        sf::Color(219, 0, 0),
        sf::Color(150, 0, 0) 
    };

    const sf::Color TEXT_COLOR_NORMAL = sf::Color::White;
    const sf::Color TEXT_COLOR_HOVER = sf::Color(255, 215, 0);
    const sf::Color TITLE_COLOR = sf::Color(0, 255, 255);

    // ================== UI ELEMENTS ==================
    
    sf::Text titleText("TETRIS", font, 100);
    titleText.setFillColor(TITLE_COLOR);

    sf::Text newGameText("NEW GAME", font, 45);
    newGameText.setFillColor(TEXT_COLOR_NORMAL);

    sf::Text highScoreText("HIGH SCORES", font, 45);
    highScoreText.setFillColor(TEXT_COLOR_NORMAL);

    sf::Text helpText("HELP", font, 45);
    helpText.setFillColor(TEXT_COLOR_NORMAL);

    sf::Text exitText("EXIT", font, 45);
    exitText.setFillColor(TEXT_COLOR_NORMAL);

    // --- Level Selection Items ---
    sf::Text level1Text("LEVEL 1 (10x20)", font, 45);
    level1Text.setFillColor(TEXT_COLOR_NORMAL);

    sf::Text level2Text("LEVEL 2 (12x24)", font, 45);
    level2Text.setFillColor(TEXT_COLOR_NORMAL);

    sf::Text level3Text("LEVEL 3 (16x32)", font, 45);
    level3Text.setFillColor(TEXT_COLOR_NORMAL);

    // --- Pause Menu UI ---
    sf::Text pauseTitle("PAUSED", font, 60);
    pauseTitle.setFillColor(sf::Color::Yellow);

    sf::Text resumeText("CONTINUE", font, 35);
    resumeText.setFillColor(sf::Color::White);
    
    sf::Text pauseNewGameText("START NEW GAME", font, 35);
    pauseNewGameText.setFillColor(sf::Color::White);

    sf::Text pauseHighScoreText("HIGH SCORES", font, 35);
    pauseHighScoreText.setFillColor(sf::Color::White);

    sf::Text pauseHelpText("HELP", font, 35);
    pauseHelpText.setFillColor(sf::Color::White);

    sf::Text pauseExitText("EXIT", font, 35);
    pauseExitText.setFillColor(sf::Color::Red);

    sf::RectangleShape pauseOverlay;
    pauseOverlay.setFillColor(sf::Color(0, 0, 0, 180));

    // --- Game UI ---
    sf::RectangleShape difficultyButton(sf::Vector2f(200.f, 40.f));
    difficultyButton.setFillColor(sf::Color(60, 60, 60));
    difficultyButton.setOutlineThickness(2.f);
    difficultyButton.setOutlineColor(sf::Color::White);

    sf::Text difficultyText;
    difficultyText.setFont(font);
    difficultyText.setCharacterSize(16);
    difficultyText.setFillColor(sf::Color::White);
    difficultyText.setString("Difficulty: EASY");

    sf::RectangleShape backToMenuButton(sf::Vector2f(200.f, 40.f));
    backToMenuButton.setFillColor(sf::Color(80, 80, 80));
    backToMenuButton.setOutlineColor(sf::Color::White);
    backToMenuButton.setOutlineThickness(2.f);

    sf::Text backToMenuText("BACK TO MENU", font, 16);
    backToMenuText.setFillColor(sf::Color::White);

    sf::Text gameOverText("GAME OVER", font, 80);
    gameOverText.setFillColor(sf::Color::Red);

    sf::Event event;
    
    // Helper to update Block Size and View based on Level selection
    // This keeps the window size fixed (Level 1 size) but shrinks blocks for larger levels
    auto updateGameDimensions = [&]() {
        // 1. Define Base Window Dimensions (Level 1: 10x20)
        float base_width = 2.0f * 10 * CELL_SIZE;  // e.g., 800
        float base_height = 1.0f * 20 * CELL_SIZE; // e.g., 600

        // 2. Calculate the scale needed to fit the new grid into the base window
        float scale_w = base_width / (2.0f * current_grid_cols);
        float scale_h = base_height / (1.0f * current_grid_rows);
        
        // Use the smaller scale to ensure blocks fit entirely
        // This acts as our new "CELL_SIZE"
        current_block_size = std::min(scale_w, scale_h);

        // 3. Ensure the window is at the base size (and centered)
        sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
        window.setSize(sf::Vector2u(base_width * SCREEN_RESIZE, base_height * SCREEN_RESIZE));
        window.setPosition(sf::Vector2i((desktop.width - base_width * SCREEN_RESIZE) / 2, 
                                       (desktop.height - base_height * SCREEN_RESIZE) / 2));
    };

    auto resetGame = [&]() {
        game_over = false;
        game_paused = false;
        lines_cleared = 0;
        score = 0;
        current_fall_speed = START_FALL_SPEED;
        fall_timer = 0;
        move_timer = 0;
        soft_drop_counter = 0;
        timer_seconds = 300;
        last_timer_update = std::chrono::steady_clock::now();
        
        // RESIZE MATRIX and Blocked Rows based on current level
        blocked_rows.assign(current_grid_rows, false);
        matrix.assign(current_grid_cols, std::vector<unsigned char>(current_grid_rows, 0));
        
        tetromino.reset(getRandomTetromino(), matrix);
        next_shape = getRandomTetromino();
        previous_time = std::chrono::steady_clock::now();
        lag = 0;
    };

    sf::Text backText("BACK", font, 30);
    backText.setFillColor(sf::Color::White);

    auto centerText = [](sf::Text& text, float windowWidth, float y) {
        sf::FloatRect bounds = text.getLocalBounds();
        text.setPosition((windowWidth - bounds.width) / 2, y);
    };

    while (window.isOpen())
    {
        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window), window.getDefaultView());

        if (!game_paused && game_started && !game_over) {
            unsigned delta_time = std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - previous_time
            ).count();
            lag += delta_time;
            previous_time += std::chrono::microseconds(delta_time);
        } else if (game_paused || (!game_started) || game_over) {
            previous_time = std::chrono::steady_clock::now();
            lag = 0;
        }

        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) 
                window.close();

            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::P)
            {
                if (game_started && !game_over)
                {
                    game_paused = !game_paused;
                    rotate_pressed = false;
                    hard_drop_pressed = false;
                }
            }

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left)
            {
                if (!game_started)
                {
                    if (!show_high_scores && !show_help && !show_level_selection) {
                        // Main menu buttons
                        if (newGameText.getGlobalBounds().contains(mousePos))
                        {
                            show_level_selection = true; 
                        }
                        else if (exitText.getGlobalBounds().contains(mousePos))
                            window.close();
                        else if (highScoreText.getGlobalBounds().contains(mousePos))
                            show_high_scores = true;
                        else if (helpText.getGlobalBounds().contains(mousePos))
                            show_help = true;
                    }
                    else if (show_level_selection)
                    {
                        // Level Selection Logic with Dynamic Block Sizing
                        bool levelSelected = false;
                        
                        if (level1Text.getGlobalBounds().contains(mousePos))
                        {
                            current_grid_cols = 10; current_grid_rows = 20;
                            levelSelected = true;
                        }
                        else if (level2Text.getGlobalBounds().contains(mousePos))
                        {
                            current_grid_cols = 12; current_grid_rows = 24;
                            levelSelected = true;
                        }
                        else if (level3Text.getGlobalBounds().contains(mousePos))
                        {
                            current_grid_cols = 16; current_grid_rows = 32;
                            levelSelected = true;
                        }
                        
                        // Back button in Level Select
                        if (backText.getGlobalBounds().contains(mousePos)) {
                             show_level_selection = false;
                        }
                        else if (levelSelected) {
                            show_level_selection = false;
                            game_started = true;
                            updateGameDimensions(); // <--- UPDATE BLOCK SIZE
                            resetGame();
                        }
                    }
                    else {
                        if (show_high_scores || show_help)
                        {
                            if (backText.getGlobalBounds().contains(mousePos)) {
                                show_high_scores = false;
                                show_help = false;
                            }
                        }
                    }
                }
                else
                {
                    if (game_paused)
                    {
                        if (!show_high_scores && !show_help)
                        {
                            if (resumeText.getGlobalBounds().contains(mousePos))
                            {
                                game_paused = false;
                            }
                            else if (pauseNewGameText.getGlobalBounds().contains(mousePos))
                            {
                                resetGame(); 
                            }
                            else if (pauseHighScoreText.getGlobalBounds().contains(mousePos))
                            {
                                show_high_scores = true;
                            }
                            else if (pauseHelpText.getGlobalBounds().contains(mousePos))
                            {
                                show_help = true;
                            }
                            else if (pauseExitText.getGlobalBounds().contains(mousePos))
                            {
                                window.close();
                            }
                        }
                        else
                        {
                            if (backText.getGlobalBounds().contains(mousePos)) {
                                show_high_scores = false;
                                show_help = false;
                            }
                        }
                    }
                    else
                    {
                        if (difficultyButton.getGlobalBounds().contains(mousePos))
                        {
                            visual_hard_mode = !visual_hard_mode;
                            if (visual_hard_mode) {
                                difficultyText.setString("Difficulty: HARD");
                                difficultyButton.setFillColor(sf::Color(120, 30, 30));
                                current_fall_speed = std::max(1, int(current_fall_speed * 0.9f));
                            } else {
                                difficultyText.setString("Difficulty: EASY");
                                difficultyButton.setFillColor(sf::Color(60, 60, 60));
                                current_fall_speed = int(current_fall_speed * 1.1f);
                            }
                        }

                        if (backToMenuButton.getGlobalBounds().contains(mousePos))
                        {
                            game_started = false;
                            game_paused = false;
                            show_high_scores = false;
                            show_help = false;
                            // Reset to Level 1 dimensions when returning to menu
                            current_grid_cols = 10; current_grid_rows = 20;
                            current_block_size = CELL_SIZE;
                            updateGameDimensions();
                        }
                    }
                }
            }

            if (game_started && !game_paused && event.type == sf::Event::KeyReleased)
            {
                switch (event.key.code)
                {
                    case sf::Keyboard::C:
                    case sf::Keyboard::Z: rotate_pressed = false; break;
                    case sf::Keyboard::Down: soft_drop_counter = 0; break;
                    case sf::Keyboard::Left:
                    case sf::Keyboard::Right: move_timer = 0; break;
                    case sf::Keyboard::Space: hard_drop_pressed = false; break;
                    case sf::Keyboard::Enter:
                        if (game_over) {
                            resetGame();
                        }
                        break;
                    default: break;
                }
            }
        }

        window.clear(sf::Color(0, 0, 0));

        // ================== MENU RENDER ==================
        if (!game_started)
        {
            window.setView(window.getDefaultView()); 
            float winW = window.getSize().x;

            if (!show_high_scores && !show_help && !show_level_selection)
            {
                centerText(titleText, winW, 80.f);

                centerText(newGameText, winW, 250.f);
                if(newGameText.getGlobalBounds().contains(mousePos)) newGameText.setFillColor(TEXT_COLOR_HOVER);
                else newGameText.setFillColor(TEXT_COLOR_NORMAL);

                centerText(highScoreText, winW, 320.f);
                if(highScoreText.getGlobalBounds().contains(mousePos)) highScoreText.setFillColor(TEXT_COLOR_HOVER);
                else highScoreText.setFillColor(TEXT_COLOR_NORMAL);

                centerText(helpText, winW, 390.f);
                if(helpText.getGlobalBounds().contains(mousePos)) helpText.setFillColor(TEXT_COLOR_HOVER);
                else helpText.setFillColor(TEXT_COLOR_NORMAL);

                centerText(exitText, winW, 460.f);
                if(exitText.getGlobalBounds().contains(mousePos)) exitText.setFillColor(TEXT_COLOR_HOVER);
                else exitText.setFillColor(TEXT_COLOR_NORMAL);

                window.draw(titleText);
                window.draw(newGameText);
                window.draw(highScoreText);
                window.draw(helpText);
                window.draw(exitText);
            }
            else if (show_level_selection)
            {
                sf::Text title("SELECT LEVEL", font, 60);
                title.setFillColor(TITLE_COLOR);
                centerText(title, winW, 100.f);
                window.draw(title);

                centerText(level1Text, winW, 250.f);
                if(level1Text.getGlobalBounds().contains(mousePos)) level1Text.setFillColor(TEXT_COLOR_HOVER);
                else level1Text.setFillColor(TEXT_COLOR_NORMAL);
                window.draw(level1Text);

                centerText(level2Text, winW, 320.f);
                if(level2Text.getGlobalBounds().contains(mousePos)) level2Text.setFillColor(TEXT_COLOR_HOVER);
                else level2Text.setFillColor(TEXT_COLOR_NORMAL);
                window.draw(level2Text);

                centerText(level3Text, winW, 390.f);
                if(level3Text.getGlobalBounds().contains(mousePos)) level3Text.setFillColor(TEXT_COLOR_HOVER);
                else level3Text.setFillColor(TEXT_COLOR_NORMAL);
                window.draw(level3Text);
                
                backText.setString("BACK");
                centerText(backText, winW, 500.f);
                window.draw(backText);
            }
            else if (show_high_scores)
            {
                sf::Text title("HIGH SCORES", font, 50);
                centerText(title, winW, 50.f);
                window.draw(title);

                sf::Text scoresText;
                scoresText.setFont(font);
                scoresText.setCharacterSize(30);
                scoresText.setFillColor(sf::Color::White);

                std::stringstream hs;
                for (int i = 0; i < HIGH_SCORE_COUNT; ++i)
                    hs << std::setw(2) << i + 1 << ". " << high_scores[i] << "\n";

                scoresText.setString(hs.str());
                centerText(scoresText, winW, 150.f);
                window.draw(scoresText);

                backText.setCharacterSize(30);
                centerText(backText, winW, 500.f);
                window.draw(backText);
            }
            else if (show_help)
            {
                sf::Text title("HELP", font, 50);
                centerText(title, winW, 40.f);
                window.draw(title);

                sf::Text helpContent;
                helpContent.setFont(font);
                helpContent.setCharacterSize(22);
                helpContent.setFillColor(sf::Color::White);

                std::stringstream hs;
                hs << "Controls:\n";
                hs << "Left/Right: Move\n";
                hs << "Down: Soft Drop\n";
                hs << "Space: Hard Drop\n";
                hs << "C/Z: Rotate\n";
                hs << "Enter: Restart Game\n";
                hs << "P: Pause Game\n\n";
                hs << "Game Rules:\n";
                hs << "- Fill horizontal lines to clear them.\n";
                hs << "- Avoid letting blocks reach the top.\n";
                hs << "- Easy mode has only 4 tetrominos.\n";
                hs << "- Hard mode has all 7 tetrominos.\n";

                helpContent.setString(hs.str());
                helpContent.setPosition(50.f, 120.f); 
                window.draw(helpContent);

                backText.setCharacterSize(30);
                centerText(backText, winW, 500.f);
                window.draw(backText);
            }
        }
        // ================== GAME RENDER & LOGIC ==================
        else
        {
            // Set View to fit Dynamic Grid using current_block_size
            // This ensures that 2*cols * block_size equals the window width
            window.setView(sf::View(sf::FloatRect(0, 0, 2 * current_block_size * current_grid_cols, current_block_size * current_grid_rows)));

            // Draw Board Background
            sf::RectangleShape boardBackground(sf::Vector2f(current_block_size * current_grid_cols, current_block_size * current_grid_rows));
            boardBackground.setFillColor(sf::Color(50, 50, 50)); 
            window.draw(boardBackground);

            // ======== TIMER LOGIC ========
            if (!game_paused) {
                auto now = std::chrono::steady_clock::now();
                auto timer_delta = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_timer_update).count();

                if (timer_delta >= 1000) 
                {
                    last_timer_update = now;
                    if (timer_seconds > 0) timer_seconds--;
                    else
                    {
                        timer_seconds = 300; 
                        if (!game_over)
                        {
                            // Use dynamic rows
                            unsigned char block_row = current_grid_rows - 1; 
                            blocked_rows[block_row] = true; 
                        }
                    }
                }
            }

            // ======== GAME UPDATE ========
            if (!game_paused) {
                while (FRAME_DURATION <= lag)
                {
                    lag -= FRAME_DURATION;

                    if (!game_over)
                    {
                        bool landed = false;

                        if (!rotate_pressed)
                        {
                            if (sf::Keyboard::isKeyPressed(sf::Keyboard::C))
                            {
                                rotate_pressed = true;
                                tetromino.rotate(1, matrix);
                            }
                            else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Z))
                            {
                                rotate_pressed = true;
                                tetromino.rotate(0, matrix);
                            }
                        }

                        if (!move_timer)
                        {
                            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left))
                            {
                                move_timer = 1;
                                tetromino.move_left(matrix);
                            }
                            else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right))
                            {
                                move_timer = 1;
                                tetromino.move_right(matrix);
                            }
                        }
                        else move_timer = (1 + move_timer) % MOVE_SPEED;

                        if (fall_timer == current_fall_speed)
                        {
                            if (!tetromino.move_down(matrix))
                                landed = true;
                            fall_timer = 0;
                        }
                        else fall_timer++;

                        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))
                        {
                            soft_drop_counter++;
                            if (soft_drop_counter >= SOFT_DROP_SPEED)
                            {
                                if (!tetromino.move_down(matrix))
                                    landed = true;
                                soft_drop_counter = 0;
                                fall_timer = 0;
                            }
                        }
                        else soft_drop_counter = 0;

                        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Space) && !hard_drop_pressed)
                        {
                            hard_drop_pressed = true;
                            while (tetromino.move_down(matrix)) {}
                            landed = true;
                        }

                        if (landed)
                        {
                            tetromino.update_matrix(matrix);

                            unsigned char lines = tetromino.clear_lines(matrix);
                            if (lines > 0)
                            {
                                lines_cleared += lines;
                                switch (lines)
                                {
                                    case 1: score += 10; break;
                                    case 2: score += 30; break;
                                    case 3: score += 60; break;
                                    default: score += 100; break;
                                }

                                if (current_fall_speed > 1)
                                    current_fall_speed -= lines;
                            }

                            if (tetromino.reset(next_shape, matrix) == 0)
                            {
                                game_over = true;
                                int rank = try_insert_high_score(score);
                                if (rank != -1)
                                {
                                    std::cout << "NEW HIGH SCORE! Rank: " << rank << "\n";
                                }
                            }
                            else
                            {
                                next_shape = getRandomTetromino();
                            }
                        }
                    }
                }
            }

            // ================= RENDER GAME =================
            // USE current_block_size INSTEAD OF CELL_SIZE FOR RENDERING
            sf::RectangleShape cell(sf::Vector2f(current_block_size - 1, current_block_size - 1));
            sf::Color game_over_color(200, 200, 200);

            for (unsigned char x = 0; x < current_grid_cols; x++)
            {
                for (unsigned char y = 0; y < current_grid_rows; y++)
                {
                    cell.setPosition(current_block_size * x, current_block_size * y);

                    if (y < blocked_rows.size() && blocked_rows[y]) 
                        cell.setFillColor(cell_colors[8]);
                    else if (game_over && matrix[x][y] != 0)
                        cell.setFillColor(game_over_color);
                    else
                        cell.setFillColor(cell_colors[matrix[x][y]]);

                    window.draw(cell);
                }
            }

            Tetromino ghost = tetromino;
            while (ghost.move_down(matrix)) {}
            cell.setFillColor(game_over ? game_over_color : sf::Color(180, 180, 180, 200));
            for (Position& p : ghost.get_minos())
            {
                cell.setPosition(current_block_size * p.x, current_block_size * p.y);
                if (!game_over) window.draw(cell);
            }

            for (Position& p : tetromino.get_minos())
            {
                cell.setPosition(current_block_size * p.x, current_block_size * p.y);
                cell.setFillColor(game_over ? game_over_color : cell_colors[1 + tetromino.get_shape()]);
                window.draw(cell);
            }

            // ---- NEXT TETROMINO PREVIEW ----
            // Determine the center of the sidebar. 
            // Grid is 0 to cols. Sidebar is cols to 2*cols.
            // Sidebar Center is at 1.5 * cols.
            float sidebar_center_logical = 1.5f * current_grid_cols * current_block_size;
            float sidebar_y_start = 0.25f * current_grid_rows * current_block_size;
            
            // Draw the 5x5 box (sized by current block size)
            sf::RectangleShape preview_border(sf::Vector2f(5 * current_block_size, 5 * current_block_size));
            preview_border.setFillColor(sf::Color(20, 20, 20)); 
            preview_border.setOutlineThickness(-1 * (current_block_size / CELL_SIZE)); // Adjust border thickness based on scale
            preview_border.setOutlineColor(sf::Color::White);
            preview_border.setPosition(sidebar_center_logical - 2.5f * current_block_size, sidebar_y_start - 2.5f * current_block_size);
            window.draw(preview_border);

            // Get the shape definition (local coordinates usually 0,1,2...)
            std::vector<Position> next_minos = get_tetromino(next_shape, 0, 0);

            // Calculate exact center of the shape to fix distortion
            float min_x = 100, max_x = -100, min_y = 100, max_y = -100;
            for(auto& m : next_minos) {
                if(m.x < min_x) min_x = m.x;
                if(m.x > max_x) max_x = m.x;
                if(m.y < min_y) min_y = m.y;
                if(m.y > max_y) max_y = m.y;
            }
            float shape_center_x = (min_x + max_x) / 2.0f;
            float shape_center_y = (min_y + max_y) / 2.0f;

            // Target center is 2.5 (center of 5x5 box: 0..5)
            float offset_x = 2.5f - shape_center_x;
            float offset_y = 2.5f - shape_center_y;

            sf::RectangleShape preview_cell(sf::Vector2f(current_block_size - 1, current_block_size - 1));
            preview_cell.setFillColor(cell_colors[1 + next_shape]);
            
            // Draw shape centered in the box
            for (Position& mino : next_minos)
            {
                float x = (sidebar_center_logical - 2.5f * current_block_size) + (mino.x + offset_x) * current_block_size;
                float y = (sidebar_y_start - 2.5f * current_block_size) + (mino.y + offset_y) * current_block_size;
                
                preview_cell.setPosition(x, y);
                window.draw(preview_cell);
            }

            // ---- INFO TEXT (Sidebar) ----
            // Switch to DefaultView to handle Text Overlay
            window.setView(window.getDefaultView());

            sf::Text infoText;
            infoText.setFont(font);
            infoText.setCharacterSize(12);
            infoText.setFillColor(sf::Color::White);

            float speed_multiplier = static_cast<float>(START_FALL_SPEED) / current_fall_speed;

            std::stringstream ss;
            ss << std::fixed << std::setprecision(2);
            ss << "Score: " << score << "\n";
            ss << "Lines Cleared: " << lines_cleared << "\n";
            ss << "Speed: " << speed_multiplier << "x\n";
            ss << "Timer: " << static_cast<int>(timer_seconds) << "s\n\n";
            ss << "Controls:\n";
            ss << "Left/Right: Move\n";
            ss << "Down: Soft Drop\n";
            ss << "Space: Hard Drop\n";
            ss << "C/Z: Rotate\n";
            ss << "P: Pause\n";
            ss << "Enter: Restart";

            infoText.setString(ss.str());
            
            // Since the Window is fixed, we can calculate Sidebar X as a percentage of window width
            // Sidebar always takes up 50% of the width. Its center is at 75%.
            float screenSidebarX = window.getSize().x * 0.75f;
            float screenSidebarY = sidebar_y_start * (static_cast<float>(window.getSize().y) / (current_block_size * current_grid_rows));
            
            // Center Text Horizontally based on its own width
            sf::FloatRect textBounds = infoText.getLocalBounds();
            infoText.setPosition(screenSidebarX - textBounds.width / 2, screenSidebarY + 160.f);
            window.draw(infoText);

            // Center Buttons Horizontally based on their fixed width (200)
            float textBottomY = infoText.getGlobalBounds().top + infoText.getGlobalBounds().height;
            
            difficultyButton.setPosition(screenSidebarX - 100.f, textBottomY + 15.f);
            difficultyText.setPosition(difficultyButton.getPosition().x + 20.f,
                                       difficultyButton.getPosition().y + 8.f);
            window.draw(difficultyButton);
            window.draw(difficultyText);

            backToMenuButton.setPosition(screenSidebarX - 100.f, textBottomY + 70.f);
            backToMenuText.setPosition(backToMenuButton.getPosition().x + 20.f,
                                    backToMenuButton.getPosition().y + 8.f);
            window.draw(backToMenuButton);
            window.draw(backToMenuText);

            // ================== GAME OVER OVERLAY ==================
            if (game_over)
            {
                centerText(gameOverText, window.getSize().x, window.getSize().y / 2 - 50);
                window.draw(gameOverText);
            }

            // ================== PAUSE MENU RENDER ==================
            if (game_paused)
            {
                pauseOverlay.setSize(sf::Vector2f(window.getSize().x, window.getSize().y));
                window.draw(pauseOverlay);

                if (!show_high_scores && !show_help)
                {
                    float windowW = window.getSize().x;
                    float startY = 200.f;
                    float stepY = 50.f;

                    centerText(pauseTitle, windowW, startY - 80);
                    
                    centerText(resumeText, windowW, startY);
                    centerText(pauseNewGameText, windowW, startY + stepY);
                    centerText(pauseHighScoreText, windowW, startY + stepY * 2);
                    centerText(pauseHelpText, windowW, startY + stepY * 3);
                    centerText(pauseExitText, windowW, startY + stepY * 4);

                    window.draw(pauseTitle);
                    window.draw(resumeText);
                    window.draw(pauseNewGameText);
                    window.draw(pauseHighScoreText);
                    window.draw(pauseHelpText);
                    window.draw(pauseExitText);
                }
                else if (show_high_scores)
                {
                    sf::Text title("HIGH SCORES", font, 40);
                    centerText(title, window.getSize().x, 100.f);
                    window.draw(title);

                    sf::Text scoresText;
                    scoresText.setFont(font);
                    scoresText.setCharacterSize(28);
                    scoresText.setFillColor(sf::Color::White);

                    std::stringstream hs;
                    for (int i = 0; i < HIGH_SCORE_COUNT; ++i)
                        hs << high_scores[i] << "\n";

                    scoresText.setString(hs.str());
                    centerText(scoresText, window.getSize().x, 180.f);
                    window.draw(scoresText);

                    backText.setString("BACK TO PAUSE");
                    centerText(backText, window.getSize().x, 500.f);
                    window.draw(backText);
                }
                else if (show_help)
                {
                    sf::Text title("HELP", font, 40);
                    centerText(title, window.getSize().x, 50.f);
                    window.draw(title);

                    sf::Text helpContent;
                    helpContent.setFont(font);
                    helpContent.setCharacterSize(22);
                    helpContent.setFillColor(sf::Color::White);

                    std::stringstream hs;
                    hs << "Controls:\n";
                    hs << "Left/Right: Move\n";
                    hs << "Down: Soft Drop\n";
                    hs << "Space: Hard Drop\n";
                    hs << "C/Z: Rotate\n";
                    hs << "P: Pause / Resume\n\n";
                    hs << "Game Rules:\n";
                    hs << "- Fill horizontal lines to clear them.\n";
                    hs << "- Avoid letting blocks reach the top.\n";
                    hs << "- Easy mode has only 4 tetrominos.\n";
                    hs << "- Hard mode has all 7 tetrominos.\n";

                    helpContent.setString(hs.str());
                    helpContent.setPosition(50.f, 120.f);
                    window.draw(helpContent);

                    backText.setString("BACK TO PAUSE");
                    centerText(backText, window.getSize().x, 500.f);
                    window.draw(backText);
                }
            }
        }

        window.display();
    }

    return 0;
}
