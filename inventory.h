#pragma once
#include <iostream>
#include <SFML/Graphics.hpp>
#include <vector>

using namespace std;

// Jeden stos w ekwipunku: który przedmiot, ile sztuk i ile zostało wytrzymałości narzędzia.
struct inventorySlot
{
    int itemID = 0;          // 0 oznacza pusty slot
    int amount = 0;
    int durability = 0;      // pozostałe użycia; 0 znaczy „to nie przedmiot zużywalny” albo „użyj wartości domyślnej”
};

// Ekwipunek gracza na 25 slotów (4 na pasku plus torba) oraz stos pod kursorem
// używany przy przeciąganiu. Rysuje też zawsze widoczny pasek szybkiego wyboru.
class Inventory
{
private:
    vector<inventorySlot> slots;

    sf::Texture inventoryTexture;
    sf::Sprite inventorySprite;

    sf::Font font;
    bool fontLoaded = false;

    sf::RectangleShape backgroundBar;   // tło za paskiem szybkiego wyboru
    sf::RectangleShape selectorBox;     // obrys wybranego slotu na pasku

    int selectedSlot = 0;               // indeks paska 0..3, wybierany klawiszami 1-4
    bool isOpen = false;

    inventorySlot cursorItem;           // stos trzymany obecnie przez mysz

    // Wsypuje amount przedmiotu itemID do slotów [begin, end). Zwraca to, co się nie zmieściło.
    int fillRange(int itemID, int amount, int begin, int end, int durability = 0);
    // Shift przenosi stos między paskiem a resztą torby.
    void quickMove(int index);
    // Wkłada stos z kursora z powrotem do torby, używane przy zamykaniu ekwipunku.
    void returnCursorItem();
    // Slot pod mousePos albo -1. invPos to lewy górny róg panelu ekwipunku.
    int slotIndexAt(sf::Vector2f mousePos, sf::Vector2f invPos) const;

public:
    // Wczytuje teksturę ekwipunku i czcionkę oraz tworzy 25 pustych slotów.
    Inventory();

    void draw(sf::RenderWindow& window);
    // Otwiera albo zamyka torbę. Zamknięcie zwraca stos z kursora do torby.
    void toggle();
    bool getIsOpen() const;
    // Wybiera slot paska. index musi być z zakresu 0..3.
    void selectSlot(int index);

    const sf::Font* getFont() const;

    // Dodaje stos, najpierw łącząc z istniejącymi slotami. Zwraca false, gdy część się nie zmieściła.
    bool addItem(int itemID, int amount = 1);
    // Usuwa amount z wybranego slotu paska. Zwraca false, gdy ten slot jest pusty.
    bool useSelectedItem(int amount = 1);
    inventorySlot getSelectedItem() const;

    // Pozycja na ekranie slotu index w panelu zaczynającym się w invPos.
    sf::Vector2f getSlotPosition(int index, sf::Vector2f invPos) const;
    // Lewy przycisk: podnieś, połóż albo zamień stos pod kursorem.
    void handleMouseClick(sf::Vector2f mousePos, sf::RenderWindow& window);
    // Prawy przycisk: odłącz jedną sztukę ze stosu albo połóż jedną z kursora.
    void handleRightClick(sf::Vector2f mousePos, sf::RenderWindow& window);

    int countItem(int itemID) const;
    // Usuwa amount przedmiotu itemID z dowolnego miejsca w torbie. Używane przez wytwarzanie.
    void removeItem(int itemID, int amount);
    // Zużywa wytrzymałość wybranego narzędzia albo broni. Slot czyści się przy zerze.
    void damageSelectedItem(int amount = 1);
};
