#pragma once
#include <SFML/Graphics.hpp>
#include <string>

// Wspólne rysowanie paska szybkiego wyboru i panelu wytwarzania.
// Rozmiar slotu i odstęp są w pikselach ekranu, nie w kafelkach świata.
namespace ui
{
    constexpr float SLOT_SIZE = 42.f; 
    constexpr float SLOT_PAD  = 5.f;   


    // Wypełnione tło slotu. highlighted to kolor „ten przepis da się wytworzyć”.
    void drawSlot(sf::RenderTarget& target, sf::Vector2f pos, float size, bool highlighted = false);

    // Półprzezroczysty biały kwadrat na slocie pod myszą.
    void drawHover(sf::RenderTarget& target, sf::Vector2f pos, float size);

    // Ikona itemID, wyśrodkowana w slocie. Bloki biorą prostokąt z arkusza terenu.
    void drawItemIcon(sf::RenderTarget& target, int itemID, sf::Vector2f slotPos, float slotSize,
                      sf::Color tint = sf::Color::White);

    // Liczba w stosie w rogu. Ilość 1 nie jest rysowana.
    void drawAmount(sf::RenderTarget& target, const sf::Font* font, int amount,
                    sf::Vector2f slotPos, float slotSize);

    // Cienki pasek wzdłuż dołu slotu narzędzia albo broni.
    void drawDurability(sf::RenderTarget& target, int itemID, int durability,
                        sf::Vector2f slotPos, float slotSize);

    // Etykieta z nazwą, która podąża za myszą.
    void drawTooltip(sf::RenderTarget& target, const sf::Font* font, const std::string& text,
                     sf::Vector2f mousePos);
}
