#pragma once
#include <vector>
#include <SFML/Graphics.hpp>
#include "inventory.h"
#include "item.h"

// Jeden stos wejściowy wymagany przez przepis.
struct Ingredient
{
    int itemID;
    int amount;
};

// Przepis: zużyj składniki, potem dodaj resultID do ekwipunku.
struct Recipe
{
    std::vector<Ingredient> inputs;
    int resultID;
    int resultAmount = 1;
};

// Lista przepisów i panel rysowany obok ekwipunku.
// Nie da się go kopiować, bo ma sens tylko jako jedyny panel trzymany przez main.cpp.
class Crafting
{
public:
    // Wypełnia recipes wbudowaną listą (patyki, kilof, miecz).
    Crafting();

    Crafting(const Crafting&) = delete;
    Crafting& operator=(const Crafting&) = delete;

    const std::vector<Recipe>& getRecipes() const { return recipes; }
    // Prawda, gdy inv ma każde wejście przepisu.
    bool canCraft(const Recipe& recipe, const Inventory& inv) const;
    // Usuwa składniki i dodaje wynik. Oddaje składniki, gdy wynik się nie mieści.
    bool craft(const Recipe& recipe, Inventory& inv) const;

    // Rysuje jeden slot na przepis. Sloty, na które gracza stać, są podświetlone.
    void draw(sf::RenderWindow& window, const Inventory& inv);

    // Wytwarza przepis pod kursorem. Zwraca true, gdy kliknięcie trafiło w panel.
    bool handleClick(sf::Vector2f guiMousePos, sf::RenderWindow& window, Inventory& inv);

private:
    std::vector<Recipe> recipes;
};
