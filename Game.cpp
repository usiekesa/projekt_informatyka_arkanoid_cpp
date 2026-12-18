#include "Game.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>

Stone::Stone(sf::Vector2f startPos, sf::Vector2f rozmiar, int L)
{
    m_punktyZycia = L;
    m_jestZniszczony = false;
    this->setPosition(startPos);
    this->setSize(rozmiar);
    setOutlineThickness(2.f);
    setOutlineColor(sf::Color::Black);
    aktualizujKolor();
}

const std::array<sf::Color, 4> Stone::m_colorLUT = {
    sf::Color::Transparent, // L = 0
    sf::Color::Red,         // L = 1
    sf::Color::Yellow,      // L = 2
    sf::Color::Blue         // L = 3
};

void Stone::trafienie()
{
    if (m_jestZniszczony)
    {
        return;
    }

    m_punktyZycia = m_punktyZycia - 1;
    aktualizujKolor();
    if (m_punktyZycia <= 0)
    {
        m_jestZniszczony = true;
    }
}

void Stone::aktualizujKolor()
{
    if (m_punktyZycia >= 0 && m_punktyZycia < static_cast<int>(m_colorLUT.size()))
    {
        this->setFillColor(m_colorLUT[m_punktyZycia]);
    }
}

bool Stone::isDestroyed() const
{
    return m_jestZniszczony;
}

void Stone::draw(sf::RenderTarget& target) const
{
    if (!m_jestZniszczony)
    {
        target.draw(*this);
    }
}

Pilka::Pilka(float sx, float sy, float svx, float svy, float sr)
{
    x = (sx < 0) ? 100.f : sx;
    y = (sy < 0) ? 100.f : sy;
    r = (sr < 0) ? 20.f : sr;
    vx = svx;
    vy = svy;

    shape.setRadius(r);
    shape.setOrigin({r, r});
    shape.setPosition({x, y});
    shape.setFillColor(sf::Color::White);
}

Paletka::Paletka(float sx, float sy, float svx, float sw, float sg)
{
    x = (sx < 0) ? 320.f : sx;
    y = sy;
    vx = svx;
    w = sw;
    g = sg;

    shape.setSize({w, g});
    shape.setOrigin({w / 2.f, g / 2.f});
    shape.setPosition({x, y});
    shape.setFillColor(sf::Color::Red);
}

void Pilka::move()
{
    y = y + vy;
    x = x + vx;
    shape.setPosition({x, y});
}

void Pilka::bounceX()
{
    vx = vx * -1;
}

void Pilka::bounceY()
{
    vy = vy * -1;
}

void Pilka::reset(const sf::Vector2f& pos, const sf::Vector2f& vel)
{
    x = pos.x;
    y = pos.y;
    vx = vel.x;
    vy = vel.y;
    shape.setPosition({x, y});
}

void Pilka::collideWalls(float width, float height)
{
    if (x - r <= 0 || x + r >= width)
    {
        bounceX();
    }
    if (y - r <= 0)
    {
        bounceY();
    }
}

bool Pilka::collidePaddle(const Paletka& p)
{
    float halfW = p.getSzerokosc() / 2.f;
    float halfH = p.getWysokosc() / 2.f;

    if (vy > 0 &&
        x + r >= p.getX() - halfW &&
        x - r <= p.getX() + halfW &&
        y + r >= p.getY() - halfH &&
        y - r <= p.getY() + halfH)
    {
        vy = -std::abs(vy);
        return true;
    }
    return false;
}

bool Pilka::collideStone(const Stone& s)
{
    if (s.isDestroyed())
        return false;

    sf::Vector2f pos = s.getPosition();
    sf::Vector2f size = s.getSize();

    float closestX = std::clamp(x, pos.x, pos.x + size.x);
    float closestY = std::clamp(y, pos.y, pos.y + size.y);

    float dx = x - closestX;
    float dy = y - closestY;

    if (dx * dx + dy * dy <= r * r)
    {
        float overlapLeft = (x + r) - pos.x;
        float overlapRight = (pos.x + size.x) - (x - r);
        float overlapTop = (y + r) - pos.y;
        float overlapBottom = (pos.y + size.y) - (y - r);

        float minOverlapX = std::min(overlapLeft, overlapRight);
        float minOverlapY = std::min(overlapTop, overlapBottom);

        if (minOverlapX < minOverlapY)
            bounceX();
        else
            bounceY();

        return true;
    }
    return false;
}

void Pilka::draw(sf::RenderTarget& target)
{
    target.draw(shape);
}

void Paletka::moveLeft()
{
    x = x - vx;
    shape.setPosition({x, y});
}

void Paletka::moveRight()
{
    x = x + vx;
    shape.setPosition({x, y});
}

void Paletka::clampToBounds(float width)
{
    if (x - w / 2.f < 0)
    {
        x = w / 2.f;
    }
    if (x + w / 2.f > width)
    {
        x = width - w / 2.f;
    }
    shape.setPosition({x, y});
}

void Paletka::setPosition(const sf::Vector2f& pos)
{
    x = pos.x;
    y = pos.y;
    shape.setPosition({x, y});
}

void Paletka::draw(sf::RenderTarget& target)
{
    target.draw(shape);
}

void GameState::capture(const Paletka& pal, const Pilka& pilka, const std::vector<Stone>& bloki, int currentScore)
{
    paddlePosition = {pal.getX(), pal.getY()};
    ballPosition = {pilka.getX(), pilka.getY()};
    ballVelocity = {pilka.getVx(), pilka.getVy()};
    score = currentScore;

    blocks.clear();

    for (const auto& blok : bloki)
    {
        if (!blok.isDestroyed())
        {
            sf::Vector2f pos = blok.getPosition();
            blocks.push_back({pos.x, pos.y, blok.getHP()});
        }
    }
}

bool GameState::saveToFile(const std::string& filename) const
{
    std::ofstream file(filename);
    if (!file.is_open())
        return false;

    file << "PADDLE " << paddlePosition.x << " " << paddlePosition.y << "\n";
    file << "BALL " << ballPosition.x << " " << ballPosition.y << " "
         << ballVelocity.x << " " << ballVelocity.y << "\n";
    file << "BLOCKS_COUNT " << blocks.size() << "\n";

    for (const auto& block : blocks)
    {
        file << block.x << " " << block.y << " " << block.hp << "\n";
    }

    file << "SCORE " << score << "\n";

    file.close();
    return !file.fail();
}

bool GameState::loadFromFile(const std::string& filename)
{
    std::ifstream file(filename);
    if (!file.is_open())
        return false;

    std::string label;
    sf::Vector2f loadedPaddlePos;
    sf::Vector2f loadedBallPos;
    sf::Vector2f loadedBallVel;
    int blocksCount = 0;

    if (!(file >> label >> loadedPaddlePos.x >> loadedPaddlePos.y) || label != "PADDLE")
        return false;

    if (!(file >> label >> loadedBallPos.x >> loadedBallPos.y >> loadedBallVel.x >> loadedBallVel.y) || label != "BALL")
        return false;

    if (!(file >> label >> blocksCount) || label != "BLOCKS_COUNT" || blocksCount < 0)
        return false;

    std::vector<BlockData> loadedBlocks;
    for (int i = 0; i < blocksCount; ++i)
    {
        float x = 0.f;
        float y = 0.f;
        int hp = 0;
        if (!(file >> x >> y >> hp))
            return false;
        loadedBlocks.push_back({x, y, hp});
    }

    // Opcjonalna linia SCORE (zachowuje kompatybilnosc ze starszym zapis.txt)
    int loadedScore = 0;
    std::string extraLabel;
    if (file >> extraLabel)
    {
        if (extraLabel != "SCORE" || !(file >> loadedScore) || loadedScore < 0)
            return false;
    }

    paddlePosition = loadedPaddlePos;
    ballPosition = loadedBallPos;
    ballVelocity = loadedBallVel;
    blocks = std::move(loadedBlocks);
    score = loadedScore;

    return true;
}

void GameState::apply(Paletka& p, Pilka& b, std::vector<Stone>& stones, const sf::Vector2f& blockSize) const
{
    p.setPosition(paddlePosition);
    b.reset(ballPosition, ballVelocity);

    stones.clear();
    for (const auto& data : blocks)
    {
        if (data.hp > 0)
        {
            stones.emplace_back(sf::Vector2f{data.x, data.y}, blockSize, data.hp);
        }
    }
}

Game::Game()
    : pal(400.f, 500.f, 8.f, 100.f, 20.f)
    , pilka(400.f, 350.f, 4.f, 3.f, 8.f)
{
    for (int y = 0; y < ILOSC_WIERSZY; y++)
    {
        for (int x = 0; x < ILOSC_KOLUMN; x++)
        {
            float posX = x * (ROZMIAR_BLOKU_X + ODSTEP);
            float posY = OFFSET_Y + y * (ROZMIAR_BLOKU_Y + ODSTEP);
            int L = (y < 1) ? 3 : (y < 3) ? 2 : 1;
            bloki.emplace_back(sf::Vector2f{posX, posY}, sf::Vector2f{ROZMIAR_BLOKU_X, ROZMIAR_BLOKU_Y}, L);
        }
    }
}

void Game::saveCurrentState()
{
    savedState.capture(pal, pilka, bloki, score);
    hasSavedState = true;
}

void Game::togglePause()
{
    if (!isPaused)
    {
        saveCurrentState();
        isPaused = true;
    }
    else
    {
        isPaused = false;
    }
}

bool Game::loadSavedState()
{
    if (!hasSavedState)
        return false;

    savedState.apply(pal, pilka, bloki, {ROZMIAR_BLOKU_X, ROZMIAR_BLOKU_Y});
    score = savedState.getScore();
    isGameOver = false;
    isPaused = false;
    return true;
}

bool Game::saveToFile(const std::string& filename)
{
    saveCurrentState();
    return savedState.saveToFile(filename);
}

bool Game::loadFromFile(const std::string& filename)
{
    GameState tempState;
    if (!tempState.loadFromFile(filename))
        return false;

    tempState.apply(pal, pilka, bloki, {ROZMIAR_BLOKU_X, ROZMIAR_BLOKU_Y});
    score = tempState.getScore();
    savedState = std::move(tempState);
    hasSavedState = true;
    isGameOver = false;
    isPaused = false;
    return true;
}

void Game::update(sf::Time dt)
{
    if (isPaused || isGameOver)
        return;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
    {
        pal.moveLeft();
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
    {
        pal.moveRight();
    }
    pal.clampToBounds(WIDTH);

    pilka.move();
    pilka.collideWalls(WIDTH, HEIGHT);
    if (pilka.collidePaddle(pal))
    {
        std::cout << "HIT PADDLE\n";
    }
    for (auto& blok : bloki)
    {
        if (pilka.collideStone(blok))
        {
            blok.trafienie();
            score += 10;
            if (blok.isDestroyed())
            {
                score += 20;
            }
            break;
        }
    }

    bloki.erase(
        std::remove_if(bloki.begin(), bloki.end(), [](const Stone& s) {
            return s.isDestroyed();
        }),
        bloki.end()
    );

    if (bloki.empty())
    {
        std::cout << "WYGRANA! Wynik: " << score << "\n";
        isGameOver = true;
    }
    else if (pilka.getY() - pilka.getRadius() > HEIGHT)
    {
        std::cout << "MISS! KONIEC GRY. Wynik: " << score << "\n";
        isGameOver = true;
    }
}

void Game::render(sf::RenderTarget& target)
{
    pal.draw(target);
    pilka.draw(target);
    for (const auto& blok : bloki)
    {
        blok.draw(target);
    }
}