#pragma once
#include <SFML/Graphics.hpp>
#include <array>
#include <string>
#include <vector>

class Stone;

class Paletka
{
    private:
        float x;  // pozycja
        float y;
        float vx; // predkosc
        float w;  // szerokosc
        float g;  // grubosc
        sf::RectangleShape shape;

    public:
        Paletka(float sx = 320, float sy = 450, float svx = 80, float sw = 10, float sg = 5);
        void moveLeft();
        void moveRight();
        void clampToBounds(float width);
        void setPosition(const sf::Vector2f& pos);
        void draw(sf::RenderTarget& target);
        float getX() const { return x; }
        float getY() const { return y; }
        float getSzerokosc() const { return w; }
        float getWysokosc() const { return g; }
};

class Pilka
{
    private:
        float x, y;   // pozycja
        float vx, vy; // predkosc
        float r;      // promien
        sf::CircleShape shape;

    public:
        Pilka(float sx = 100, float sy = 100, float svx = -10, float svy = 5, float sr = 20);
        void move();
        void bounceX();
        void bounceY();
        void reset(const sf::Vector2f& pos, const sf::Vector2f& vel);
        void draw(sf::RenderTarget& target);
        void collideWalls(float width, float height);
        bool collidePaddle(const Paletka& p);
        bool collideStone(const Stone& s);
        float getX() const { return x; }
        float getY() const { return y; }
        float getVx() const { return vx; }
        float getVy() const { return vy; }
        float getRadius() const { return r; }
};

class Stone : public sf::RectangleShape
{
    private:
        int m_punktyZycia;
        bool m_jestZniszczony;
        static const std::array<sf::Color, 4> m_colorLUT;

    public:
        Stone(sf::Vector2f startPos, sf::Vector2f rozmiar, int L);

        void trafienie();
        void aktualizujKolor();
        bool isDestroyed() const;
        void draw(sf::RenderTarget& target) const;
        int getHP() const { return m_punktyZycia; }
};

struct BlockData
{
    float x, y;
    int hp;
};

class GameState
{
    private:
        sf::Vector2f paddlePosition;
        sf::Vector2f ballPosition;
        sf::Vector2f ballVelocity;
        std::vector<BlockData> blocks;
        int score = 0;

    public:
        GameState() = default;
        GameState(const Paletka& pal, const Pilka& pilka, const std::vector<Stone>& bloki, int currentScore = 0)
        {
            capture(pal, pilka, bloki, currentScore);
        }
        void capture(const Paletka& pal, const Pilka& pilka, const std::vector<Stone>& bloki, int currentScore = 0);
        bool saveToFile(const std::string& filename) const;
        bool loadFromFile(const std::string& filename);
        void apply(Paletka& p, Pilka& b, std::vector<Stone>& stones, const sf::Vector2f& blockSize) const;
        int getScore() const { return score; }
};

class Game
{
    private:
        static constexpr float WIDTH = 800.f;
        static constexpr float HEIGHT = 600.f;
        static constexpr int ILOSC_KOLUMN = 6;
        static constexpr int ILOSC_WIERSZY = 7;
        static constexpr float ROZMIAR_BLOKU_Y = 25.f;
        static constexpr float ODSTEP = 2.f;
        static constexpr float OFFSET_Y = 50.f;
        static constexpr float ROZMIAR_BLOKU_X = (WIDTH - (ILOSC_KOLUMN - 1) * ODSTEP) / ILOSC_KOLUMN;

        Paletka pal;
        Pilka pilka;
        std::vector<Stone> bloki;
        GameState savedState;
        int score = 0;
        bool isGameOver = false;
        bool isPaused = false;
        bool hasSavedState = false;

    public:
        Game();
        void update(sf::Time dt);
        void render(sf::RenderTarget& target);
        void saveCurrentState();
        void togglePause();
        bool loadSavedState();
        bool saveToFile(const std::string& filename);
        bool loadFromFile(const std::string& filename);
        int getScore() const { return score; }
        bool getIsGameOver() const { return isGameOver; }
        bool getIsPaused() const { return isPaused; }
};