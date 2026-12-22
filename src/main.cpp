#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include <fstream>
#include <algorithm> // For std::sort and std::max

// Structure to hold score data
struct ScoreEntry {
    std::string name;
    int score;
};

// --- FILE I/O FUNCTIONS ---

// Function to save the score
void SaveScoreToFile(const std::string& name, int score) {
    std::ofstream outFile("highscores.txt", std::ios::app);
    if (outFile.is_open()) {
        outFile << name << " " << score << "\n";
        outFile.close();
    }
}

// Fixed: Using std::vector instead of raw pointers to prevent memory leaks/crashes
std::vector<ScoreEntry> GetSortedScores() {
    std::ifstream inFile("highscores.txt");
    std::vector<ScoreEntry> scores;
    ScoreEntry entry;

    while (inFile >> entry.name >> entry.score) {
        scores.push_back(entry);
    }

    // Modern sorting: Highest score first
    std::sort(scores.begin(), scores.end(), [](const ScoreEntry& a, const ScoreEntry& b) {
        return a.score > b.score;
    });

    return scores;
}

int LoadHighScore() {
    std::vector<ScoreEntry> scores = GetSortedScores();
    if (scores.empty()) return 0;
    return scores[0].score;
}

// --- MAIN GAME FUNCTION ---

void RunFlappyGame(sf::RenderWindow& window) {
    // Standard setup
    sf::View gameView(sf::FloatRect(0.f, 0.f, 800.f, 450.f));
    window.setView(gameView);

    // Audio
    sf::Music music;
    if (!music.openFromFile("assets/audio/Background.ogg")) { /* Handle error */ }
    music.setLoop(true);
    music.setVolume(30.f);
    music.play();

    sf::SoundBuffer gameOverBuffer;
    sf::Sound gameOverSound;
    if (gameOverBuffer.loadFromFile("assets/audio/flap-game-over.ogg")) {
        gameOverSound.setBuffer(gameOverBuffer);
    }

    const int screenWidth = 800;
    const int screenHeight = 450;

    // Font Loading
    sf::Font font;
    if (!font.loadFromFile("assets/fonts/arial.ttf")) {
        // Fallback or error handling
    }

    // Textures & Sprites
    sf::Texture menuPageTex, gameOverTex, birdTex, pipeTex, bgTex, leaderTex;
    menuPageTex.loadFromFile("assets/images/Menu_Theme.png");
    gameOverTex.loadFromFile("assets/images/Game_Over.png");
    birdTex.loadFromFile("assets/images/Bird.png");
    pipeTex.loadFromFile("assets/images/Pipe.png");
    bgTex.loadFromFile("assets/images/Background.png");
    leaderTex.loadFromFile("assets/images/Leader.png");

    sf::Sprite menuPage(menuPageTex);
    menuPage.setScale(800.f / menuPageTex.getSize().x, 450.f / menuPageTex.getSize().y);

    sf::Sprite leaderboardBg(leaderTex);
    leaderboardBg.setScale(800.f / leaderTex.getSize().x, 450.f / leaderTex.getSize().y);

    sf::Sprite background(bgTex);
    background.setScale(800.f / bgTex.getSize().x, 450.f / bgTex.getSize().y);

    sf::Sprite bird(birdTex);
    bird.setOrigin(birdTex.getSize().x / 2.f, birdTex.getSize().y / 2.f);
    bird.setScale(0.85f, 0.85f);

    sf::Sprite gameOverBoard(gameOverTex);
    gameOverBoard.setOrigin(gameOverTex.getSize().x / 2.f, gameOverTex.getSize().y / 2.f);
    gameOverBoard.setPosition(screenWidth / 2.f, screenHeight / 2.f);
    gameOverBoard.setScale(0.5f, 0.5f);

    // UI Text Setup
    sf::Text scoreText, endScoreText, bestScoreText, namePrompt, nameDisplay;
    scoreText.setFont(font);
    endScoreText.setFont(font);
    bestScoreText.setFont(font);
    namePrompt.setFont(font);
    nameDisplay.setFont(font);

    scoreText.setCharacterSize(30);
    scoreText.setPosition(20.f, 20.f);

    sf::Color boardTextColor(83, 43, 21);
    endScoreText.setFillColor(boardTextColor);
    bestScoreText.setFillColor(boardTextColor);
    endScoreText.setPosition(550.0f, 160.f);
    bestScoreText.setPosition(540.f, 230.f);

    namePrompt.setString("ENTER YOUR NAME:");
    namePrompt.setPosition(screenWidth / 2.f - 150.f, 100.f);
    nameDisplay.setPosition(screenWidth / 2.f - 50.f, 200.f);

    // Game Logic Variables
    sf::Clock scoreClock, deathClock;
    int score = 0;
    int highScore = LoadHighScore();
    float velocity = 0, gravity = 0.25f, jumpImpulse = -5.0f;

    bool inBirdMenu = true;
    bool isLeaderboard = false;
    bool isEnteringName = false;
    bool isGameOver = false;
    bool showGameOverBoard = false;
    bool scoreSaved = false;
    bool backToMenu = false;
    std::string playerName = "";

    const int PIPE_COUNT = 3;
    sf::Sprite topPipes[PIPE_COUNT], bottomPipes[PIPE_COUNT];
    float pipeSpacing = 400.f, pipeSpeed = 3.5f, gapHeight = 150.f;

    // Reset Function
    auto ResetGame = [&]() {
        bird.setPosition(100, screenHeight / 2.f);
        bird.setRotation(0);
        velocity = 0;
        scoreSaved = false;
        highScore = LoadHighScore();
        for (int i = 0; i < PIPE_COUNT; i++) {
            topPipes[i].setTexture(pipeTex);
            bottomPipes[i].setTexture(pipeTex);
            topPipes[i].setScale(1.0f, -2.0f);
            bottomPipes[i].setScale(1.0f, 2.0f);
            float startX = 600 + (i * pipeSpacing);
            float gapCenterY = (std::rand() % 150) + 150;
            topPipes[i].setPosition(startX, gapCenterY - gapHeight / 2);
            bottomPipes[i].setPosition(startX, gapCenterY + gapHeight / 2);
        }
        scoreClock.restart();
    };

    ResetGame();

    // MAIN LOOP
    while (window.isOpen() && !backToMenu) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();

            // Menu Input
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                if (inBirdMenu) {
                    if (event.mouseButton.x < window.getSize().x / 2.0f) {
                        inBirdMenu = false;
                        isEnteringName = true;
                    } else {
                        inBirdMenu = false;
                        isLeaderboard = true;
                    }
                }
            }

            // Name Entry
            if (isEnteringName && event.type == sf::Event::TextEntered) {
                if (event.text.unicode == 8 && !playerName.empty()) playerName.pop_back();
                else if (event.text.unicode < 128 && event.text.unicode > 31 && playerName.size() < 12) {
                    playerName += static_cast<char>(event.text.unicode);
                }
                nameDisplay.setString(playerName);
            }

            // Navigation
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Escape) {
                    if (isLeaderboard) { isLeaderboard = false; inBirdMenu = true; }
                    else backToMenu = true;
                }
                if (event.key.code == sf::Keyboard::Enter) {
                    if (isEnteringName && !playerName.empty()) { isEnteringName = false; ResetGame(); }
                    else if (showGameOverBoard) { isGameOver = false; showGameOverBoard = false; ResetGame(); }
                    else if (isLeaderboard) { isLeaderboard = false; inBirdMenu = true; }
                }
                if (event.key.code == sf::Keyboard::Space && !isGameOver && !inBirdMenu && !isEnteringName && !isLeaderboard) {
                    velocity = jumpImpulse;
                }
            }
        }

        // UPDATE
        if (!isGameOver && !inBirdMenu && !isEnteringName && !isLeaderboard) {
            score = static_cast<int>(scoreClock.getElapsedTime().asSeconds());
            scoreText.setString(playerName + " | Score: " + std::to_string(score));

            velocity += gravity;
            bird.move(0, velocity);
            bird.setRotation(velocity * 4.0f);

            for (int i = 0; i < PIPE_COUNT; i++) {
                topPipes[i].move(-pipeSpeed, 0);
                bottomPipes[i].move(-pipeSpeed, 0);

                if (topPipes[i].getPosition().x < -100) {
                    float gapCenterY = (std::rand() % 150) + 150;
                    topPipes[i].setPosition(topPipes[i].getPosition().x + (PIPE_COUNT * pipeSpacing), gapCenterY - gapHeight / 2);
                    bottomPipes[i].setPosition(bottomPipes[i].getPosition().x + (PIPE_COUNT * pipeSpacing), gapCenterY + gapHeight / 2);
                }

                if (bird.getGlobalBounds().intersects(topPipes[i].getGlobalBounds()) ||
                    bird.getGlobalBounds().intersects(bottomPipes[i].getGlobalBounds()) ||
                    bird.getPosition().y > screenHeight || bird.getPosition().y < 0) {
                    isGameOver = true;
                    gameOverSound.play();
                    deathClock.restart();

                    if (!scoreSaved) { SaveScoreToFile(playerName, score); scoreSaved = true; }
                    endScoreText.setString(std::to_string(score));
                    bestScoreText.setString(std::to_string(std::max(score, highScore)));
                }
            }
        }

        if (isGameOver && !showGameOverBoard && deathClock.getElapsedTime().asSeconds() > 1.0f)
            showGameOverBoard = true;

        // DRAW
        window.clear();
        if (inBirdMenu) {
            window.draw(menuPage);
        }
        else if (isLeaderboard) {
            window.draw(leaderboardBg);
            std::vector<ScoreEntry> scores = GetSortedScores();

            sf::Text lbText;
            lbText.setFont(font);
            lbText.setCharacterSize(22);
            lbText.setFillColor(sf::Color::White);
            lbText.setStyle(sf::Text::Bold);

            float rankX = 50.f, nameX = 400.f, scoreX = 680.f, startY = 160.f, rowSpacing = 48.f;

            for (int i = 0; i < std::min((int)scores.size(), 5); i++) {
                float currentY = startY + (i * rowSpacing);

                lbText.setString(std::to_string(i + 1));
                lbText.setPosition(rankX, currentY);
                window.draw(lbText);

                lbText.setString(scores[i].name);
                lbText.setOrigin(lbText.getLocalBounds().width / 2.f, 0);
                lbText.setPosition(nameX, currentY);
                window.draw(lbText);
                lbText.setOrigin(0, 0);

                lbText.setString(std::to_string(scores[i].score));
                lbText.setPosition(scoreX, currentY);
                window.draw(lbText);
            }
        }
        else if (isEnteringName) {
            window.draw(background);
            window.draw(namePrompt);
            window.draw(nameDisplay);
        }
        else {
            window.draw(background);
            for (int i = 0; i < PIPE_COUNT; i++) {
                window.draw(topPipes[i]);
                window.draw(bottomPipes[i]);
            }
            window.draw(bird);
            if (isGameOver) {
                if (showGameOverBoard) {
                    window.draw(gameOverBoard);
                    window.draw(endScoreText);
                    window.draw(bestScoreText);
                }
            } else {
                window.draw(scoreText);
            }
        }
        window.display();
    }
}

using namespace sf;
using namespace std;

struct PongScore {
    std::string playerName;
    int points;
};

// --- Function to save the Pong score ---
void SavePongHighScore(const std::string& playerName, int points) {
    std::ofstream outFile("pong_leaderboard.txt", std::ios::app);
    if (outFile.is_open()) {
        outFile << playerName << " " << points << "\n";
        outFile.close();
    }
}

// --- Function to load and sort Pong scores ---
PongScore* GetSortedPongLeaderboard(int& playerCount) {
    std::ifstream inFile("pong_leaderboard.txt");
    PongScore* leaderboard = new PongScore[100];
    playerCount = 0;

    while (playerCount < 100 && inFile >> leaderboard[playerCount].playerName >> leaderboard[playerCount].points) {
        playerCount++;
    }

    for (int i = 0; i < playerCount - 1; i++) {
        for (int j = 0; j < playerCount - i - 1; j++) {
            if (leaderboard[j].points < leaderboard[j + 1].points) {
                PongScore temp = leaderboard[j];
                leaderboard[j] = leaderboard[j + 1];
                leaderboard[j + 1] = temp;
            }
        }
    }
    return leaderboard;
}
void RunPongGame(RenderWindow& window) {
    // --- SETUP ---
    View gameView(FloatRect(0.f, 0.f, 800.f, 600.f));
    window.setView(gameView);
    Font font;
    if (!font.loadFromFile("assets/fonts/arial.ttf")) {}

    // --- AUDIO ---
    sf::Music backgroundMusic, overMusic;
    backgroundMusic.openFromFile("assets/audio/stadiumsound.ogg");
    backgroundMusic.setLoop(true);
    backgroundMusic.setVolume(50.f);

    overMusic.openFromFile("assets/audio/over.ogg");
    overMusic.setLoop(false); // Score sound should not loop
    overMusic.setVolume(70.f);

    // --- TEXTURES ---
    Texture backgroundTexture, menuTexture, NameTexture, playerTexture, enemyTexture, ballTexture, logoTexture, overTexture,leadTexture;
    backgroundTexture.loadFromFile("assets/images/Stadium.png");
    menuTexture.loadFromFile("assets/images/Menu.png");
    NameTexture.loadFromFile("assets/images/Name.png");
    playerTexture.loadFromFile("assets/images/player.png");
    enemyTexture.loadFromFile("assets/images/enemy.png");
    ballTexture.loadFromFile("assets/images/ball.png");
    logoTexture.loadFromFile("assets/images/logo.png");
    overTexture.loadFromFile("assets/images/over.png");
    leadTexture.loadFromFile("assets/images/lead.png");

    // --- SPRITES ---
    //background
    Sprite backgroundSprite(backgroundTexture);
    backgroundSprite.setScale(800.f / backgroundTexture.getSize().x, 600.f / backgroundTexture.getSize().y);
    //menu
    Sprite menuSprite(menuTexture);
    menuSprite.setScale(800.f / menuTexture.getSize().x, 600.f / menuTexture.getSize().y);
    //leadership
     Sprite leadSprite(leadTexture);
    leadSprite.setScale(800.f / leadTexture.getSize().x, 600.f / leadTexture.getSize().y);
    //name
    Sprite NameSprite(NameTexture);
    NameSprite.setScale(800.f / NameTexture.getSize().x, 600.f / NameTexture.getSize().y);
    //over
    Sprite overSprite(overTexture);
    overSprite.setScale(800.f / overTexture.getSize().x, 600.f / overTexture.getSize().y);

    // for teh ronaldo messi and the ball
    Sprite player(playerTexture),
    enemy(enemyTexture),
    ball(ballTexture);
    float paddleWidth = 100.f, paddleHeight = 90.f;
    player.setScale(paddleWidth / playerTexture.getSize().x, paddleHeight / playerTexture.getSize().y);
    enemy.setScale(paddleWidth / enemyTexture.getSize().x, paddleHeight / enemyTexture.getSize().y);
    ball.setScale(20.f / ballTexture.getSize().x, 20.f / ballTexture.getSize().y);



   //for logo
Sprite logoSprite(logoTexture);
float logoWidth = 280.f;
logoSprite.setScale(logoWidth / logoTexture.getSize().x, logoWidth / logoTexture.getSize().x);
float logoX = (800.f / 2.f) - (logoSprite.getGlobalBounds().width / 2.f);
float logoY = -80.f;
logoSprite.setPosition(logoX, logoY);

    Text uiText;
    uiText.setFont(font);
    uiText.setCharacterSize(24);
    uiText.setFillColor(Color::White);

    bool inMenu = true, isEnteringName1 = false, isEnteringName2 = false;
    bool isGameOver = false, isShowingScores = false;
    string player1Name = "", player2Name = "", winnerName = "";
    int score1 = 0, score2 = 0;
    Vector2f ballSpeed(5.f, 5.f);

    auto ResetMatch = [&]() {
        player.setPosition(17.f, 250.f);
        enemy.setPosition(690.f, 250.f);
        ball.setPosition(390.f, 290.f);
        ballSpeed = Vector2f((rand() % 2 == 0 ? 5.f : -5.f), (rand() % 2 == 0 ? 4.f : -4.f));
    };

    ResetMatch();

    while (window.isOpen()) {
        Event event;
        while (window.pollEvent(event)) {
            if (event.type == Event::Closed) window.close();

            if (event.type == Event::TextEntered && !isShowingScores) {
                if (event.text.unicode == 8) {
                    if (isEnteringName1 && !player1Name.empty()) player1Name.pop_back();
                    if (isEnteringName2 && !player2Name.empty()) player2Name.pop_back();
                }
                else if (event.text.unicode > 31 && event.text.unicode < 128) {
                    if (isEnteringName1) player1Name += static_cast<char>(event.text.unicode);
                    else if (isEnteringName2) player2Name += static_cast<char>(event.text.unicode);
                }
            }

            if (event.type == Event::KeyPressed) {
                if (event.key.code == Keyboard::Escape) return;
                if (event.key.code == Keyboard::LShift || event.key.code == Keyboard::RShift) {
                    if (inMenu || isGameOver) isShowingScores = !isShowingScores;
                }
                if (event.key.code == Keyboard::Enter) {
                    if (isShowingScores) isShowingScores = false;
                    else if (inMenu) { inMenu = false; isEnteringName1 = true; }
                    else if (isEnteringName1 && !player1Name.empty()) { isEnteringName1 = false; isEnteringName2 = true; }
                    else if (isEnteringName2 && !player2Name.empty()) {
                        isEnteringName2 = false; score1 = 0; score2 = 0;
                        ResetMatch();
                        backgroundMusic.play();
                        overMusic.stop();
                    }
                    else if (isGameOver) { isGameOver = false; inMenu = true; player1Name = ""; player2Name = ""; }
                }
            }
        }

        // --- for the movement of the player ---
        if (!inMenu && !isEnteringName1 && !isEnteringName2 && !isGameOver && !isShowingScores) {
            if (Keyboard::isKeyPressed(Keyboard::W) && player.getPosition().y > 0) player.move(0, -7);
            if (Keyboard::isKeyPressed(Keyboard::S) && player.getPosition().y < 600 - paddleHeight) player.move(0, 7);
            if (Keyboard::isKeyPressed(Keyboard::O) && enemy.getPosition().y > 0) enemy.move(0, -7);
            if (Keyboard::isKeyPressed(Keyboard::L) && enemy.getPosition().y < 600 - paddleHeight) enemy.move(0, 7);

            ball.move(ballSpeed);
            // bouncing of the wall
            if (ball.getPosition().y <= 0 || ball.getPosition().y >= 580) ballSpeed.y *= -1;
            if (ball.getGlobalBounds().intersects(player.getGlobalBounds())) ballSpeed.x = abs(ballSpeed.x) * 1.05f;
            if (ball.getGlobalBounds().intersects(enemy.getGlobalBounds())) ballSpeed.x = -abs(ballSpeed.x) * 1.05f;

            //adding to the score
            if (ball.getPosition().x < 0) {
                score2++;
                if (score2 >= 5) {
                    isGameOver = true; winnerName = player2Name; backgroundMusic.stop();
                    SavePongHighScore(winnerName, score2);
                } else ResetMatch();
            }
            if (ball.getPosition().x > 800) {
                score1++;

                if (score1 >= 5) {
                    isGameOver = true; winnerName = player1Name; backgroundMusic.stop();
                    SavePongHighScore(winnerName, score1);
                } else ResetMatch();
            }
        }

        // --- DRAWING ---
        window.clear(Color(10, 10, 15));
      if (isShowingScores) {
    window.draw(leadSprite);

    int count = 0;
    PongScore* list = GetSortedPongLeaderboard(count);

    float startY = 220.f;      // Vertical start for the first entry
    float rowSpacing = 55.f;   // Gap between each row

    // Column X-positions (adjust these to center inside the boxes)
    float rankX = 100.f;
    float teamX = 460.f;
    float scoreX = 760.f;

    for (int i = 0; i < (count > 6 ? 6 : count); i++) {
        float currentY = startY + (i * rowSpacing);

        // 1. Draw Ranking (#1, #2, etc.)
        uiText.setString(to_string(i + 1));
        uiText.setPosition(rankX, currentY);
        // Center text in slot:
        uiText.setOrigin(uiText.getLocalBounds().width / 2.f, 0);
        window.draw(uiText);

        // 2. Draw Name (TEAM)
        uiText.setString(list[i].playerName);
        uiText.setOrigin(uiText.getLocalBounds().width / 2.f, 0);
        uiText.setPosition(teamX, currentY);
        window.draw(uiText);

        // 3. Draw Score
        uiText.setString(to_string(list[i].points));
        uiText.setOrigin(uiText.getLocalBounds().width / 2.f, 0);
        uiText.setPosition(scoreX, currentY);
        window.draw(uiText);
        cout<<endl;
        cout<<endl;
    }



    delete[] list;
}
        else if (inMenu) {
            window.draw(menuSprite);
            uiText.setPosition(250.f, 250.f);
            window.draw(uiText);
        }
        else if (isEnteringName1 || isEnteringName2) {
            window.draw(NameSprite);
            uiText.setString(isEnteringName1 ? "PLAYER 1: " + player1Name : "PLAYER 2: " + player2Name);
            uiText.setPosition(250.f, 280.f);
            window.draw(uiText);
        }
        else if (isGameOver) {
            window.draw(overSprite);
            uiText.setString("WINNER: " + winnerName + "\nScore: " + to_string((winnerName == player1Name ? score1 : score2)) + "\n\n[ENTER] Menu");
            uiText.setPosition(250.f, 250.f);
            window.draw(uiText);
        }
        else {
            window.draw(backgroundSprite);
            window.draw(logoSprite);
            window.draw(player); window.draw(enemy); window.draw(ball);
            uiText.setString(to_string(score1) + " : " + to_string(score2));
            uiText.setPosition(370.f, 40.f);
            window.draw(uiText);
        }
        window.display();
    }
}



const int WINDOW_WIDTH = 1200;
const int WINDOW_HEIGHT = 800;
const int SIDEBAR_WIDTH = 200;
const int GRID_SIZE = 800;
int checkWin(int board[3][3]) {
    // Check Rows
    for (int i = 0; i < 3; i++) {
        if (board[i][0] != 0 && board[i][0] == board[i][1] && board[i][1] == board[i][2]) {
            return i + 1; // Returns 1 or 2
        }
    }

    // Check Columns
    for (int i = 0; i < 3; i++) {
        if (board[0][i] != 0 && board[0][i] == board[1][i] && board[1][i] == board[2][i]) {
            return i + 4; // Returns 1 or 2
        }
    }

    // Check Diagonals
    if (board[0][0] != 0 && board[0][0] == board[1][1] && board[1][1] == board[2][2]) {
        return 7;
    }
    if (board[0][2] != 0 && board[0][2] == board[1][1] && board[1][1] == board[2][0]) {
        return 8;
    }

    // Check for Draw (Full Board)
   // Check for Draw
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) if (board[i][j] == 0) return 0;

    return 9;
}
void TicTacToe(sf::RenderWindow& window) {
    sf::View gameView(sf::FloatRect(0.f, 0.f, (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT));
    window.setView(gameView);

    sf::Texture texGrid, texX, texO, texP1, texP2, texBack, texWinBG, texStartScreen;

    sf::Font font;
    font.loadFromFile("assets/fonts/arial.ttf");

    texGrid.loadFromFile("assets/images/Grid0.png");
    texX.loadFromFile("assets/images/neox.png");
    texO.loadFromFile("assets/images/neono.png");

    if (!texStartScreen.loadFromFile("assets/images/1st.png")) {}
    if (!texWinBG.loadFromFile("assets/images/again.png")) {}

    sf::Sprite sStartScreen(texStartScreen);
    float scaleX = (float)WINDOW_WIDTH / texStartScreen.getSize().x;
    float scaleY = (float)WINDOW_HEIGHT / texStartScreen.getSize().y;
    sStartScreen.setScale(scaleX, scaleY);
    sStartScreen.setPosition(0.f, 0.f);

    sf::Sprite sBack(texBack);
    sf::Sprite sGrid(texGrid);
    sf::Sprite sWinBG;

    sf::SoundBuffer moveBuffer;
    sf::Sound moveSound;
    if (moveBuffer.loadFromFile("assets/audio/move-click.ogg")) {
        moveSound.setBuffer(moveBuffer);
    }

    // --- PLAYER NAMES & SCORE LOGIC ---
    std::string name1 = "";
    std::string name2 = "";
    int score1 = 0;
    int score2 = 0;
    bool matchOver = false;

    // Name Entry State Variables
    bool isNaming = false;
    int namingStep = 1; // 1 for Player 1, 2 for Player 2

    float playableHeight = (float)WINDOW_HEIGHT * 0.88f;
    float topMargin = (WINDOW_HEIGHT - playableHeight) / 2.f;
    float zoomFactor = 1.55f;
    float offsetX = (GRID_SIZE * (zoomFactor - 1.0f)) / 2.0f;
    float offsetY = (playableHeight * (zoomFactor - 1.0f)) / 2.0f;
    float heightAdjust = 0.74f;
    float colSquish = 0.50f;
    float zoomedCellWidth = ((GRID_SIZE * zoomFactor) / 3.f) * colSquish;
    float zoomedCellHeight = ((playableHeight * zoomFactor) / 3.f) * heightAdjust;
    float globalNudgeX = 300.0f;
    float globalNudgeY = 100.0f;

    sGrid.setScale(((float)GRID_SIZE / texGrid.getSize().x) * zoomFactor, (playableHeight / texGrid.getSize().y) * zoomFactor);
    sGrid.setPosition(-35,-189);

    bool isGameStarted = false;
    int board[3][3] = {0};
    int turn = 1;
    int gameStatus = 0;

    sf::Clock winClock;
    bool clockStarted = false;
    float messageDelay = 3.0f;

    sf::Color xColor(255, 80, 80);
    sf::Color oColor(80, 80, 255);

     sf::Music backgroundMusic;
    if (!backgroundMusic.openFromFile("assets/audio/pongbd0.ogg"))
    {
        // Error handling: you can choose to exit or just continue without music
        // return -1;
    }

    backgroundMusic.setLoop(true);
    backgroundMusic.setVolume(50.f);
    backgroundMusic.play();

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();

            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) return;

            // 1. START SCREEN
            if (!isGameStarted && !isNaming) {
                if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                    if (event.mouseButton.x < window.getSize().x / 2.0f) {
                        isNaming = true; // Trigger Name Entry instead of immediate start
                    }
                }
            }
            // 2. NAME ENTRY LOGIC
            else if (isNaming) {
                if (event.type == sf::Event::TextEntered) {
                    if (event.text.unicode == 8) { // Backspace
                        if (namingStep == 1 && !name1.empty()) name1.pop_back();
                        else if (namingStep == 2 && !name2.empty()) name2.pop_back();
                    }
                    else if (event.text.unicode == 13 || event.text.unicode == 10) { // Enter
                        if (namingStep == 1 && !name1.empty()) namingStep = 2;
                        else if (namingStep == 2 && !name2.empty()) {
                            isNaming = false;
                            isGameStarted = true;
                        }
                    }
                    else if (event.text.unicode < 128 && event.text.unicode > 31) { // Normal keys
                        if (namingStep == 1 && name1.length() < 12) name1 += static_cast<char>(event.text.unicode);
                        else if (namingStep == 2 && name2.length() < 12) name2 += static_cast<char>(event.text.unicode);
                    }
                }
            }
            // 3. GAMEPLAY
            else if (!matchOver) {
                bool isGameOver = (gameStatus != 0 && winClock.getElapsedTime().asSeconds() > messageDelay);
                bool restartPressed = (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Enter);
                bool restartClicked = (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left);
                bool rKeyPressed = (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::R);

                if ((isGameOver && (restartPressed || restartClicked)) || rKeyPressed) {
                    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) board[i][j] = 0;
                    gameStatus = 0;
                    turn = 1;
                    clockStarted = false;
                }

                if (gameStatus == 0 && event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                    sf::Vector2f mPos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
                    float relativeX = mPos.x - (SIDEBAR_WIDTH - offsetX) - globalNudgeX;
                    float relativeY = mPos.y - (topMargin - offsetY) - globalNudgeY;

                    if (relativeX >= 0 && relativeX < (3 * zoomedCellWidth) && relativeY >= 0 && relativeY < (3 * zoomedCellHeight)) {
                        int col = (int)(relativeX / zoomedCellWidth);
                        int row = (int)(relativeY / zoomedCellHeight);
                        if (row >= 0 && row < 3 && col >= 0 && col < 3 && board[row][col] == 0) {
                            board[row][col] = turn;
                            moveSound.play();
                            gameStatus = checkWin(board);

                            if (gameStatus > 0 && gameStatus < 9) {
                                if (turn == 1) score2++; else score1++;
                                if (score1 == 3 || score2 == 3) matchOver = true;
                            }
                            turn = (turn == 1) ? 2 : 1;
                        }
                    }
                }
            }
        }

        if (gameStatus != 0 && !clockStarted) {
            winClock.restart();
            clockStarted = true;
        }

        window.clear();

        if (!isGameStarted && !isNaming) {
            window.draw(sStartScreen);
        }
        else if (isNaming) {
            // Draw Name Entry Screen
            sf::Text title("PLAYER " + std::to_string(namingStep) + " NAME:", font, 50);
            title.setPosition(window.getSize().x / 2.f - 200, window.getSize().y / 2.f - 100);

            sf::Text input(namingStep == 1 ? name1 + "_" : name2 + "_", font, 60);
            input.setFillColor(namingStep == 1 ? xColor : oColor);
            input.setPosition(window.getSize().x / 2.f - 200, window.getSize().y / 2.f);

            window.draw(title);
            window.draw(input);
        }
        else {
            window.draw(sBack);
            window.draw(sGrid);

            sf::Text scoreText(name1 + ": " + std::to_string(score1) + "  |  " + name2 + ": " + std::to_string(score2), font, 30);
            scoreText.setPosition(20, 20);
            window.draw(scoreText);

            for (int i = 0; i < 3; i++) {
                for (int j = 0; j < 3; j++) {
                    if (board[i][j] != 0) {
                        sf::Sprite s;
                        s.setTexture(board[i][j] == 1 ? texX : texO);
                        sf::FloatRect b = s.getLocalBounds();
                        s.setOrigin(b.width / 2.f, b.height / 2.f);
                        float posX = (SIDEBAR_WIDTH - offsetX) + (j * zoomedCellWidth) + (zoomedCellWidth / 2.f) + globalNudgeX;
                        float posY = (topMargin - offsetY) + (i * zoomedCellHeight) + (zoomedCellHeight / 2.f) + globalNudgeY;
                        s.setPosition(posX, posY);
                        float iconScale = (std::min(zoomedCellWidth, zoomedCellHeight) * 0.75f) / std::max(b.width, b.height);
                        s.setScale(iconScale, iconScale);
                        window.draw(s);
                    }
                }
            }

            if (gameStatus == 0) {
                sf::Text turnText((turn == 1 ? name2 : name1) + "'S TURN", font, 40);
                turnText.setFillColor(turn == 1 ? xColor : oColor);
                turnText.setOutlineThickness(2);
                turnText.setOutlineColor(sf::Color::Black);
                sf::FloatRect tRect = turnText.getLocalBounds();
                turnText.setOrigin(tRect.width / 2.f, tRect.height / 2.f);
                turnText.setPosition(window.getSize().x / 2.f, 40.f);
                window.draw(turnText);
            }

            if (gameStatus != 0 && winClock.getElapsedTime().asSeconds() > messageDelay) {
                sWinBG.setTexture(texWinBG);
                sf::FloatRect bgRect = sWinBG.getLocalBounds();
                float scaleX = (window.getSize().x * 0.9995f) / bgRect.width;
                sWinBG.setScale(scaleX, scaleX);
                sWinBG.setOrigin(bgRect.width / 2.f, bgRect.height / 2.f);
                sWinBG.setPosition(window.getSize().x / 2.f, window.getSize().y / 2.f);
                window.draw(sWinBG);

                std::string resultStr;
                if (matchOver) {
                    resultStr = (score1 == 3 ? name2 : name1) + " IS THE CHAMPION!";
                } else {
                    resultStr = (gameStatus == 9) ? "DRAW!" : (turn == 2 ? name2 + " WINS ROUND!" : name1 + " WINS ROUND!");
                }

                sf::Text msg(resultStr, font, 60);
                msg.setFillColor(sf::Color(0,128,0));
                msg.setOutlineThickness(3);
                msg.setOutlineColor(sf::Color::Black);
                sf::FloatRect tr = msg.getLocalBounds();
                msg.setOrigin(tr.width / 2.f, tr.height / 2.f);
                msg.setPosition(window.getSize().x / 2.f, window.getSize().y / 1.4f);
                window.draw(msg);
            }
        }
        window.display();
    }
}

const int WIDTH = 1280;
const int HEIGHT = 720;
const float PI = 3.14159265f;

float gTime = 0;

// ---------------- RANDOM ----------------

unsigned int randomSeed = 1234567;

void seedRandom(unsigned int seed)
{
    randomSeed = seed;
}

int randomInt(int max)
{
    randomSeed = randomSeed * 1664525u + 1013904223u;
    return (randomSeed >> 16) % max;
}

// ---------------- MATH ----------------

float sinApprox(float x)
{
    while(x > PI) x -= 2 * PI;
    while(x < -PI) x += 2 * PI;

    float x2 = x * x;

    return x * (1 - x2/6 + (x2*x2)/120 - (x2*x2*x2)/5040);
}

float cosApprox(float x)
{
    return sinApprox(x + PI/2);
}

// ---------------- STRING COPY ----------------

void copyString(char* dest, const char* src)
{
    int i = 0;
    while(src[i] != '\0')
    {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

// ---------------- STAR FIELD ----------------

struct Star
{
    float x;
    float y;
    float speed;
};

const int STAR_COUNT = 120;

class StarField
{
private:

    Star stars[STAR_COUNT];

public:

    void init()
    {
        for(int i=0;i<STAR_COUNT;i++)
        {
            stars[i].x = (float)randomInt(WIDTH);
            stars[i].y = (float)randomInt(HEIGHT);
            stars[i].speed = 0.5f + (randomInt(100)/100.0f);
        }
    }

    void update(float dt)
    {
        for(int i=0;i<STAR_COUNT;i++)
        {
            stars[i].y += stars[i].speed * 60 * dt;

            if(stars[i].y > HEIGHT)
            {
                stars[i].y = 0;
                stars[i].x = randomInt(WIDTH);
            }
        }
    }

    void draw(sf::RenderTarget& target)
    {
        sf::RectangleShape pixel;

        for(int i=0;i<STAR_COUNT;i++)
        {
            pixel.setSize(sf::Vector2f(2,2));
            pixel.setPosition(stars[i].x,stars[i].y);
            pixel.setFillColor(sf::Color(150,220,255));

            target.draw(pixel);
        }
    }
};

// ---------------- GRID FLOOR ----------------

class GridFloor
{
private:

    float travel;

public:

    void init()
    {
        travel = 0;
    }

    void update(float dt)
    {
        travel += dt*0.3f;

        if(travel > 1)
            travel -= 1;
    }

    void draw(sf::RenderTarget& target)
    {
        float horizon = HEIGHT * 0.7f;
        float center = WIDTH * 0.5f;

        for(int i=0;i<18;i++)
        {
            float z = (i/18.0f) + travel;

            if(z > 1) z -= 1;

            float y = horizon + z*z*(HEIGHT-horizon);

            sf::Vertex line[2] =
            {
                sf::Vertex(sf::Vector2f(0,y),sf::Color(0,200,255,120)),
                sf::Vertex(sf::Vector2f(WIDTH,y),sf::Color(0,200,255,120))
            };

            target.draw(line,2,sf::Lines);
        }

        for(int i=-10;i<=10;i++)
        {
            float xt = center + i*30;
            float xb = center + i*120;

            sf::Vertex line[2] =
            {
                sf::Vertex(sf::Vector2f(xt,horizon),sf::Color(0,180,255)),
                sf::Vertex(sf::Vector2f(xb,HEIGHT),sf::Color(0,180,255))
            };

            target.draw(line,2,sf::Lines);
        }
    }
};

// ---------------- MENU BUTTON ----------------

class Button
{
private:

    sf::RectangleShape box;
    sf::Text label;

    char name[64];

public:

    void init(sf::Font& font,const char* text,float y)
    {
        copyString(name,text);

        box.setSize(sf::Vector2f(400,70));
        box.setPosition(140,y);
        box.setFillColor(sf::Color(20,30,50,180));

        label.setFont(font);
        label.setString(text);
        label.setCharacterSize(36);
        label.setPosition(160,y+10);
    }

    bool contains(sf::Vector2i mouse)
    {
        return box.getGlobalBounds().contains(mouse.x,mouse.y);
    }

    void setSelected(bool s)
    {
        if(s)
            box.setFillColor(sf::Color(0,120,180,200));
        else
            box.setFillColor(sf::Color(20,30,50,180));
    }

    const char* getName()
    {
        return name;
    }

    void draw(sf::RenderTarget& target)
    {
        target.draw(box);
        target.draw(label);
    }
};

// ---------------- MENU ----------------

class Menu
{
private:

    Button buttons[3];

    int selected;

public:

    void init(sf::Font& font)
    {
        buttons[0].init(font,"Super Flap",300);
        buttons[1].init(font,"GRID LOCK",390);
        buttons[2].init(font,"Hyper Strike",480);

        selected = 0;
    }
int getSelected() { return selected; }

    void input(const sf::Event& event)
    {
        if(event.type == sf::Event::KeyPressed)
        {
            if(event.key.code == sf::Keyboard::Up)
            {
                selected--;
                if(selected < 0) selected = 2;
            }

            if(event.key.code == sf::Keyboard::Down)
            {
                selected++;
                if(selected > 2) selected = 0;
            }
        }
    }

    void update(sf::RenderWindow& window)
    {
        sf::Vector2i mouse = sf::Mouse::getPosition(window);

        for(int i=0;i<3;i++)
        {
            if(buttons[i].contains(mouse))
                selected = i;

            buttons[i].setSelected(i==selected);
        }
    }

    void draw(sf::RenderTarget& target)
    {
        for(int i=0;i<3;i++)
            buttons[i].draw(target);
    }
};

// ---------------- TITLE ----------------

class Title
{
private:

    sf::Text text;

public:

    void init(sf::Font& font)
    {
        text.setFont(font);
        text.setString("NEXUS");
        text.setCharacterSize(90);
        text.setPosition(100,80);
    }

    void update()
    {
        float pulse = (sinApprox(gTime*2)+1)*0.5f;

        text.setFillColor(sf::Color(
            200+55*pulse,
            220+35*pulse,
            255
        ));
    }

    void draw(sf::RenderTarget& target)
    {
        target.draw(text);
    }
};

// ---------------- MAIN ----------------

int main()
{
    seedRandom(12345);

    sf::RenderWindow window(
        sf::VideoMode(WIDTH,HEIGHT),
        "Nexus Arcade"
    );

    window.setFramerateLimit(60);

    sf::Font font;

    if(!font.loadFromFile("assets/fonts/font.ttf"))
        return 0;

 sf::Music backgroundMusic;
    if (!backgroundMusic.openFromFile("assets/audio/mainbg.ogg"))
    {
        // Error handling: you can choose to exit or just continue without music
        // return -1;
    }

    backgroundMusic.setLoop(true);
    backgroundMusic.setVolume(50.f);
    backgroundMusic.play();


    StarField stars;
    stars.init();

    GridFloor grid;
    grid.init();

    Title title;
    title.init(font);

    Menu menu;
    menu.init(font);

    sf::Clock clock;



    while(window.isOpen())
    {
        sf::Event event;

        while(window.pollEvent(event))
        {
            if(event.type == sf::Event::Closed)
                window.close();

            menu.input(event);
            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Space)
            {
                backgroundMusic.stop();
                switch (menu.getSelected()) {
                    case 0: RunFlappyGame(window); break;
                    case 1: TicTacToe(window); break;
                    case 2: RunPongGame(window); break;
                }
                if (!window.isOpen()) return 0;
                window.setView(window.getDefaultView());
                backgroundMusic.play();
                clock.restart();
            }
        }
        if (!window.isOpen()) break;
        float dt = clock.restart().asSeconds();

        gTime += dt;

        stars.update(dt);
        grid.update(dt);
        menu.update(window);
        title.update();

        window.clear(sf::Color(5,8,20));


        stars.draw(window);
        grid.draw(window);
        title.draw(window);
        menu.draw(window);

        window.display();
    }

    return 0;
}
