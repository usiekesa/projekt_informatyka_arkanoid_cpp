#include <SFML/Graphics.hpp>
#include <iostream>
#include <optional>
#include <string>
#include <vector>
#include "Game.h"

#define MAX_LICZBA_POZIOMOW 4

class Menu
{
private:
    sf::Font font;
    std::vector<sf::Text> menu;
    int selectedItem = 0;

public:
    Menu(float width, float height);
    ~Menu() = default;
    void przesunG();
    void przesunD();
    int getSelectedItem() const { return selectedItem; }
    void draw(sf::RenderWindow& window) const;
};

Menu::Menu(float width, float height)
{
    if (!font.openFromFile("arial.ttf"))
    {
        std::cerr << "Blad: nie udalo sie wczytac czcionki arial.ttf!\n";
        return;
    }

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

    Menu menu(static_cast<float>(window.getSize().x), static_cast<float>(window.getSize().y));
    Game game;
    sf::Clock deltaClock;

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
                            std::cout << "Ostatnie wyniki...\n";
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
                        game.saveCurrentState();
                        std::cout << "Zapisano stan gry w pamieci!\n";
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
        }

        window.display();
    }

    return 0;
}