#include <SFML/Graphics.hpp>
#include <algorithm>
#include <ctime>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>
#include "Game.h"

#define MAX_LICZBA_POZIOMOW 4

struct ScoreEntry
{
    int score = 0;
    std::string date;
};

static void centerTextOrigin(sf::Text& text)
{
    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({
        bounds.position.x + bounds.size.x / 2.f,
        bounds.position.y + bounds.size.y / 2.f
    });
}

static bool saveScoreToFile(const std::string& filename, int score)
{
    std::ofstream file(filename, std::ios::app);
    if (!file.is_open())
        return false;

    std::time_t now = std::time(nullptr);
    std::tm* tmPtr = std::localtime(&now);
    char buf[32] = "brak-daty";
    if (tmPtr != nullptr)
    {
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", tmPtr);
    }

    file << score << " " << buf << "\n";
    file.close();
    return !file.fail();
}

static std::vector<ScoreEntry> loadAllScores(const std::string& filename)
{
    std::vector<ScoreEntry> entries;
    std::ifstream file(filename);
    if (!file.is_open())
        return entries;

    std::string line;
    while (std::getline(file, line))
    {
        std::istringstream iss(line);
        ScoreEntry entry;
        if (!(iss >> entry.score))
            continue;

        std::string datePart;
        std::string timePart;
        if (iss >> datePart)
        {
            entry.date = datePart;
            if (iss >> timePart)
            {
                entry.date += " " + timePart;
            }
        }
        entries.push_back(entry);
    }

    return entries;
}

class Menu
{
private:
    sf::Font font;
    bool fontLoaded = false;
    std::vector<sf::Text> menu;
    int selectedItem = 0;

public:
    Menu(float width, float height);
    ~Menu() = default;
    void przesunG();
    void przesunD();
    int getSelectedItem() const { return selectedItem; }
    bool hasFont() const { return fontLoaded; }
    const sf::Font& getFont() const { return font; }
    void draw(sf::RenderWindow& window) const;
};

Menu::Menu(float width, float height)
{
    if (!font.openFromFile("arial.ttf"))
    {
        std::cerr << "Blad: nie udalo sie wczytac czcionki arial.ttf!\n";
        return;
    }
    fontLoaded = true;

    const std::vector<std::string> opcje = {
        "Nowa gra",
        "Wczytaj gre",
        "Ostatnie wyniki",
        "Wyjscie"
    };

    for (int i = 0; i < MAX_LICZBA_POZIOMOW; i++)
    {
        sf::Text t(font);
        t.setString(opcje[i]);
        t.setCharacterSize(30);
        t.setFillColor(i == 0 ? sf::Color::Cyan : sf::Color::White);
        t.setStyle(i == 0 ? sf::Text::Bold : sf::Text::Regular);
        t.setPosition({width / 3.f, height / (MAX_LICZBA_POZIOMOW + 1) * (i + 1)});
        menu.push_back(t);
    }
}

void Menu::draw(sf::RenderWindow& window) const
{
    for (const auto& item : menu)
    {
        window.draw(item);
    }
}

void Menu::przesunG()
{
    if (menu.empty())
        return;

    menu[selectedItem].setFillColor(sf::Color::White);
    menu[selectedItem].setStyle(sf::Text::Regular);
    selectedItem--;
    if (selectedItem < 0)
        selectedItem = static_cast<int>(menu.size()) - 1;
    menu[selectedItem].setFillColor(sf::Color::Cyan);
    menu[selectedItem].setStyle(sf::Text::Bold);
}

void Menu::przesunD()
{
    if (menu.empty())
        return;

    menu[selectedItem].setFillColor(sf::Color::White);
    menu[selectedItem].setStyle(sf::Text::Regular);
    selectedItem++;
    if (selectedItem >= static_cast<int>(menu.size()))
        selectedItem = 0;
    menu[selectedItem].setFillColor(sf::Color::Cyan);
    menu[selectedItem].setStyle(sf::Text::Bold);
}

enum class AppState { Menu, Playing, Scores, Exiting };

int main()
{
    sf::RenderWindow window(sf::VideoMode({800, 600}), "Arkanoid");
    window.setFramerateLimit(60);

    const float winW = static_cast<float>(window.getSize().x);
    const float winH = static_cast<float>(window.getSize().y);
    const std::string scoresFile = "wyniki.txt";

    Menu menu(winW, winH);
    Game game;
    sf::Clock deltaClock;

    sf::RectangleShape pauseOverlay({winW, winH});
    pauseOverlay.setFillColor(sf::Color(0, 0, 0, 140));

    std::optional<sf::Text> pauseTitle;
    std::optional<sf::Text> pauseHint;
    std::optional<sf::Text> hudScoreText;

    std::optional<sf::Text> scoresTitle;
    std::optional<sf::Text> scoresBest;
    std::optional<sf::Text> scoresEmpty;
    std::optional<sf::Text> scoresHint;
    std::vector<sf::Text> scoreRows;

    if (menu.hasFont())
    {
        const sf::Font& font = menu.getFont();

        pauseTitle.emplace(font);
        pauseTitle->setString("PAUZA");
        pauseTitle->setCharacterSize(48);
        pauseTitle->setFillColor(sf::Color::Cyan);
        pauseTitle->setStyle(sf::Text::Bold);
        centerTextOrigin(*pauseTitle);
        pauseTitle->setPosition({winW / 2.f, winH / 2.f - 30.f});

        pauseHint.emplace(font);
        pauseHint->setString("P - wznow | F9 - cofnij (P) | F5 - zapisz | ESC - menu");
        pauseHint->setCharacterSize(18);
        pauseHint->setFillColor(sf::Color::White);
        centerTextOrigin(*pauseHint);
        pauseHint->setPosition({winW / 2.f, winH / 2.f + 30.f});

        hudScoreText.emplace(font);
        hudScoreText->setCharacterSize(22);
        hudScoreText->setFillColor(sf::Color::White);
        hudScoreText->setPosition({12.f, 10.f});

        scoresTitle.emplace(font);
        scoresTitle->setString("Ostatnie wyniki");
        scoresTitle->setCharacterSize(36);
        scoresTitle->setFillColor(sf::Color::Cyan);
        scoresTitle->setStyle(sf::Text::Bold);
        centerTextOrigin(*scoresTitle);
        scoresTitle->setPosition({winW / 2.f, 55.f});

        scoresBest.emplace(font);
        scoresBest->setCharacterSize(20);
        scoresBest->setFillColor(sf::Color::Yellow);

        scoresEmpty.emplace(font);
        scoresEmpty->setString("Brak zapisanych wynikow.");
        scoresEmpty->setCharacterSize(24);
        scoresEmpty->setFillColor(sf::Color(180, 180, 180));
        centerTextOrigin(*scoresEmpty);
        scoresEmpty->setPosition({winW / 2.f, winH / 2.f});

        scoresHint.emplace(font);
        scoresHint->setString("ESC - powrot do menu");
        scoresHint->setCharacterSize(18);
        scoresHint->setFillColor(sf::Color(180, 180, 180));
        centerTextOrigin(*scoresHint);
        scoresHint->setPosition({winW / 2.f, winH - 45.f});
    }

    auto refreshScoresView = [&]() {
        scoreRows.clear();
        if (!menu.hasFont())
            return;

        std::vector<ScoreEntry> allScores = loadAllScores(scoresFile);
        if (allScores.empty())
            return;

        int best = allScores[0].score;
        for (const auto& entry : allScores)
        {
            if (entry.score > best)
                best = entry.score;
        }

        if (scoresBest)
        {
            scoresBest->setString("Najlepszy wynik: " + std::to_string(best) + " pkt");
            centerTextOrigin(*scoresBest);
            scoresBest->setPosition({winW / 2.f, 100.f});
        }

        const std::size_t count = std::min<std::size_t>(allScores.size(), 10);
        const sf::Font& font = menu.getFont();
        for (std::size_t i = 0; i < count; ++i)
        {
            const ScoreEntry& entry = allScores[allScores.size() - 1 - i];
            std::string line = std::to_string(i + 1) + ".  " + std::to_string(entry.score) + " pkt";
            if (!entry.date.empty())
            {
                line += "   (" + entry.date + ")";
            }

            sf::Text row(font);
            row.setString(line);
            row.setCharacterSize(22);
            row.setFillColor(sf::Color::White);
            centerTextOrigin(row);
            row.setPosition({winW / 2.f, 148.f + static_cast<float>(i) * 37.f});
            scoreRows.push_back(std::move(row));
        }
    };

    AppState currentState = AppState::Menu;

    while (window.isOpen())
    {
        sf::Time dt = deltaClock.restart();

        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }

            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                if (currentState == AppState::Menu)
                {
                    if (keyPressed->scancode == sf::Keyboard::Scancode::Up)
                    {
                        menu.przesunG();
                    }
                    else if (keyPressed->scancode == sf::Keyboard::Scancode::Down)
                    {
                        menu.przesunD();
                    }
                    else if (keyPressed->scancode == sf::Keyboard::Scancode::Enter)
                    {
                        if (menu.getSelectedItem() == 0)
                        {
                            game = Game();
                            currentState = AppState::Playing;
                        }
                        else if (menu.getSelectedItem() == 1)
                        {
                            if (game.loadFromFile("zapis.txt"))
                            {
                                std::cout << "Wczytano gre!\n";
                                currentState = AppState::Playing;
                            }
                            else
                            {
                                std::cout << "Blad: brak pliku zapis.txt lub uszkodzony zapis!\n";
                            }
                        }
                        else if (menu.getSelectedItem() == 2)
                        {
                            refreshScoresView();
                            currentState = AppState::Scores;
                        }
                        else if (menu.getSelectedItem() == 3)
                        {
                            currentState = AppState::Exiting;
                        }
                    }
                }
                else if (currentState == AppState::Playing)
                {
                    if (keyPressed->scancode == sf::Keyboard::Scancode::Escape)
                    {
                        currentState = AppState::Menu;
                    }
                    else if (keyPressed->scancode == sf::Keyboard::Scancode::P)
                    {
                        game.togglePause();
                        if (game.getIsPaused())
                        {
                            std::cout << "Pauza - zapisano stan gry w pamieci!\n";
                        }
                        else
                        {
                            std::cout << "Wznowiono gre.\n";
                        }
                    }
                    else if (keyPressed->scancode == sf::Keyboard::Scancode::F9)
                    {
                        if (game.loadSavedState())
                        {
                            std::cout << "Przywrocono stan gry z pamieci!\n";
                        }
                        else
                        {
                            std::cout << "Brak zapisanego stanu w pamieci (wcisnij najpierw P)!\n";
                        }
                    }
                    else if (keyPressed->scancode == sf::Keyboard::Scancode::F5)
                    {
                        if (game.saveToFile("zapis.txt"))
                        {
                            std::cout << "Gra zapisana!\n";
                        }
                        else
                        {
                            std::cout << "Blad: nie udalo sie zapisac gry do pliku!\n";
                        }
                    }
                }
                else if (currentState == AppState::Scores)
                {
                    if (keyPressed->scancode == sf::Keyboard::Scancode::Escape)
                    {
                        currentState = AppState::Menu;
                    }
                }
            }
        }

        if (currentState == AppState::Exiting)
        {
            window.close();
        }
        else if (currentState == AppState::Playing)
        {
            game.update(dt);
            if (game.getIsGameOver())
            {
                if (saveScoreToFile(scoresFile, game.getScore()))
                {
                    std::cout << "Zapisano wynik (" << game.getScore() << ") do " << scoresFile << "\n";
                }
                else
                {
                    std::cout << "Blad: nie udalo sie zapisac wyniku do " << scoresFile << "!\n";
                }
                currentState = AppState::Menu;
            }
        }

        window.clear(sf::Color(20, 20, 30));

        if (currentState == AppState::Menu)
        {
            menu.draw(window);
        }
        else if (currentState == AppState::Playing)
        {
            game.render(window);
            if (hudScoreText)
            {
                hudScoreText->setString("Wynik: " + std::to_string(game.getScore()));
                window.draw(*hudScoreText);
            }
            if (game.getIsPaused())
            {
                window.draw(pauseOverlay);
                if (pauseTitle) window.draw(*pauseTitle);
                if (pauseHint) window.draw(*pauseHint);
            }
        }
        else if (currentState == AppState::Scores)
        {
            if (scoresTitle) window.draw(*scoresTitle);
            if (scoreRows.empty())
            {
                if (scoresEmpty) window.draw(*scoresEmpty);
            }
            else
            {
                if (scoresBest) window.draw(*scoresBest);
                for (const auto& row : scoreRows)
                {
                    window.draw(row);
                }
            }
            if (scoresHint) window.draw(*scoresHint);
        }

        window.display();
    }

    return 0;
}