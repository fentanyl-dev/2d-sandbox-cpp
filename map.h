#pragma once

#include <vector>
#include <string>
#include <SFML/Graphics.hpp>

#include "FastNoiseLite.h"

class Inventory;

// Przedmiot leżący na ziemi po zniszczeniu bloku, czekający na podniesienie.
struct droppedItem
{
    sf::Vector2f position;
    sf::RectangleShape item;
    int itemID = 0;
};

// Świat kafelków: niebo, siatka terenu, kolizje, niszczenie bloków i luźne dropy.
// Kafelek 0 to powietrze. Pochodnie (TORCH_TILE) widać, ale nie są stałe.
class map
{
private:
    std::vector<std::vector<int>> mapData;   // wiersze identyfikatorów kafelków

    float tileSize = 16.f;
    float mapOffsetY = 0.f;

    sf::Texture sky;
    sf::Sprite skysprite;

    sf::Texture tilesetTexture;
    sf::Sprite tileSprite;

    // Prostokąt w arkuszu terenu dla identyfikatora kafelka. Pusty prostokąt znaczy „kafelek bez tekstury”.
    sf::IntRect getTileRect(int tileType);

    std::vector<droppedItem> droppedItems;

    unsigned version = 0;   // rośnie przy każdej zmianie mapy (dla oświetlenia)
    // Rysuje pochodnię jako patyk i płomień, bo pochodni nie ma na arkuszu kafelków.
    void drawTorch(sf::RenderWindow& window, sf::Vector2f pos);

public:
    static constexpr int TORCH_TILE = 13;
    // Powietrze i pochodnie nie blokują ruchu ani światła tak jak kamień.
    static bool isSolidTile(int t) { return t != 0 && t != TORCH_TILE; }

    map();

    // Wczytuje sky.png, Terrain.png i siatkę cyfr z map.txt.
    void loadMap();

    // Zastępuje mapData światem jaskiń z szumu, o szerokości width i wysokości height kafelków.
    void generateMap(int width, int height, int seed = 1337);

    // Rysuje niebo (w przestrzeni ekranu), widoczne kafelki, pochodnie i upuszczone przedmioty.
    void draw(sf::RenderWindow& window);

    // Rozmiar świata w pikselach.
    sf::Vector2f getMapSize();
    // Prawda, gdy punkt świata (x, y) leży w stałym kafelku.
    bool isSolid(float x, float y);
    // Górna krawędź, w pikselach, kafelka zawierającego (x, y).
    float getGroundY(float x, float y);

    // Y pierwszego stałego kafelka w kolumnie worldX. Służy do stawiania postaci na powierzchni.
    float getSurfaceY(float worldX);

    // Czyści kafelek i tworzy upuszczony przedmiot. Kafelki trawiaste wypadają jako ziemia. Zwraca false, gdy jest pusty.
    bool destroyTile(float worldX, float worldY);

    // Oddaje pobliskie dropy do ekwipunku i usuwa te, które się zmieściły.
    void checkItemPickup(sf::Vector2f playerPos, Inventory& inventory);

    // Identyfikator kafelka w punkcie świata albo 0, gdy punkt jest poza mapą.
    int getTile(float worldX, float worldY);
    // Wpisuje tileType do pustej komórki. Zwraca false, gdy komórka jest zajęta albo poza zakresem.
    bool placeTile(float worldX, float worldY, int tileType);
    // Prostokąt świata kafelka, który zawiera ten punkt.
    sf::FloatRect getTileBounds(float worldX, float worldY);


    int getTilesX() const { return mapData.empty() ? 0 : static_cast<int>(mapData[0].size()); }
    int getTilesY() const { return static_cast<int>(mapData.size()); }
    // Identyfikator kafelka po współrzędnych siatki. Odczyt poza zakresem zwraca 0.
    int tileAt(int tx, int ty) const;
    // Rośnie przy każdej zmianie kafelka, żeby oświetlenie mogło pominąć niezmienione klatki.
    unsigned getVersion() const { return version; }
};