// Terrain loading, noise generation, drawing, collision, and item drops.
// The map class is declared in map.h.

#include "map.h"
#include "inventory.h"
#include "FastNoiseLite.h"
#include "item.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <cmath>
#include <SFML/Graphics.hpp>

using namespace std;

// Sprites must be constructed with their textures; the files are loaded in loadMap().
map::map() : skysprite(sky), tileSprite(tilesetTexture)
{

}

// Loads the sky and tileset, then reads map.txt as one digit per tile.
void map::loadMap()
{
    if (!sky.loadFromFile("assets/world/sky.png"))
    {
        cout << "Nie udalo sie wczytac pliku sky!" << endl;
    }
    sky.setSmooth(false);
    skysprite.setTexture(sky);
    skysprite.setPosition({0.f, 0.f});

    if (!tilesetTexture.loadFromFile("assets/world/Terrain.png"))
    {
        cout << "Nie udalo sie wczytac tekstur mapy Terrain.png!" << endl;
    }
    tilesetTexture.setSmooth(false);
    tileSprite.setTexture(tilesetTexture);

    ifstream mapFile("map.txt");
    string line;
    if (mapFile)
    {
        mapData.clear();
        while (getline(mapFile, line))
        {
            vector<int> row;
            for (char c : line)
            {
                row.push_back(c - '0');
            }
            mapData.push_back(row);
        }
    }

    version++;
}

// Maps a tile id to a 16x16 cell in Terrain.png.
sf::IntRect map::getTileRect(int tileType)
{
    switch (tileType)
    {
        case 1:  return sf::IntRect({16, 0}, {16, 16});
        case 2:  return sf::IntRect({16, 16}, {16, 16});
        case 3:  return sf::IntRect({0, 16}, {16, 16});
        case 4:  return sf::IntRect({32, 16}, {16, 16});
        case 5:  return sf::IntRect({0, 0}, {16, 16});
        case 6:  return sf::IntRect({32, 0}, {16, 16});

        case 7:  return sf::IntRect({64, 0}, {16, 16});

        case 10: return sf::IntRect({0, 32}, {16, 16});
        case 11: return sf::IntRect({16, 32}, {16, 16});
        case 12: return sf::IntRect({32, 32}, {16, 16});

        case 8:  return sf::IntRect({0, 48}, {16, 16});
        case 9:  return sf::IntRect({16, 48}, {16, 16});

        default: return sf::IntRect({0, 0}, {0, 0});
    }
}

// Stand-in torch graphic: a brown stick with an orange flame.
void map::drawTorch(sf::RenderWindow& window, sf::Vector2f pos)
{
    sf::RectangleShape stick({2.f, 9.f});
    stick.setFillColor(sf::Color(120, 80, 40));
    stick.setPosition({pos.x + 7.f, pos.y + 6.f});
    window.draw(stick);

    sf::RectangleShape flame({4.f, 4.f});
    flame.setFillColor(sf::Color(255, 180, 50));
    flame.setPosition({pos.x + 6.f, pos.y + 3.f});
    window.draw(flame);
}

// Sky is drawn in the default view so it stays full-screen while the world scrolls.
void map::draw(sf::RenderWindow& window)
{
    const sf::View worldView = window.getView();

    window.setView(window.getDefaultView());

    sf::Vector2u texSize = sky.getSize();
    if (texSize.x > 0 && texSize.y > 0)
    {
        sf::Vector2f viewSize = window.getDefaultView().getSize();
        skysprite.setTextureRect(sf::IntRect({0, 0}, {static_cast<int>(texSize.x), static_cast<int>(texSize.y)}));
        skysprite.setScale({viewSize.x / texSize.x, viewSize.y / texSize.y});
        skysprite.setPosition({0.f, 0.f});
        window.draw(skysprite);
    }

    window.setView(worldView);

    if (!mapData.empty())
    {
        sf::Vector2f c = worldView.getCenter();
        sf::Vector2f s = worldView.getSize();
        int cols = static_cast<int>(mapData[0].size());

        int x0 = std::max(0, static_cast<int>(std::floor((c.x - s.x / 2.f) / tileSize)));
        int x1 = std::min(cols - 1, static_cast<int>(std::floor((c.x + s.x / 2.f) / tileSize)));
        float bottom = getMapSize().y;

        sf::RectangleShape back;
        back.setFillColor(sf::Color(40, 32, 38));

        for (int x = x0; x <= x1; x++)
        {
            float top = getSurfaceY(x * tileSize + 1.f);
            back.setPosition({x * tileSize, top});
            back.setSize({tileSize, bottom - top});
            window.draw(back);
        }
    }

    for (size_t y = 0; y < mapData.size(); y++)
    {
        for (size_t x = 0; x < mapData[y].size(); x++)
        {
            int tileType = mapData[y][x];

            if (tileType == 0) continue;

            if (tileType == TORCH_TILE)
            {
                drawTorch(window, {x * tileSize, y * tileSize + mapOffsetY});
                continue;
            }

            tileSprite.setPosition({x * tileSize, y * tileSize + mapOffsetY});
            tileSprite.setTextureRect(getTileRect(tileType));

            window.draw(tileSprite);
        }
    }

    for (const auto& drop : droppedItems)
    {
        window.draw(drop.item);
    }
}

// Converts a world point to a tile and checks isSolidTile. Out of bounds is empty.
bool map::isSolid(float x, float y)
{
    int tileX = static_cast<int>(x / tileSize); 
    int tileY = static_cast<int>((y - mapOffsetY) / tileSize);

    if (tileY < 0 || tileY >= static_cast<int>(mapData.size()))
    {
        return false;
    }

    if (tileX < 0 || tileX >= static_cast<int>(mapData[tileY].size()))
    {
        return false;
    }
    
    return isSolidTile(mapData[tileY][tileX]);
}

// Top of the tile row that contains y. x is unused; callers pass it for symmetry.
float map::getGroundY(float x, float y)
{
    int tileY = static_cast<int>((y - mapOffsetY) / tileSize);
    return tileY * tileSize + mapOffsetY;
}

// Walks a column from the top until the first solid tile.
float map::getSurfaceY(float worldX)
{
    int tileX = static_cast<int>(worldX / tileSize);

    if (tileX >= 0 && !mapData.empty() && tileX < static_cast<int>(mapData[0].size()))
    {
        for (size_t y = 0; y < mapData.size(); y++)
        {
            if (isSolidTile(mapData[y][tileX])) 
            {
                return y * tileSize + mapOffsetY;
            }
        }
    }
    return 0.f;
}

// Pixel width and height of the tile grid.
sf::Vector2f map::getMapSize()
{
    if (mapData.empty()) return {0.f, 0.f};
    
    float width = mapData[0].size() * tileSize;
    float height = mapData.size() * tileSize + mapOffsetY;

    return {width, height};
}

// Removes a tile, bumps the lighting version, and drops the matching item.
bool map::destroyTile(float worldX, float worldY)
{
    int tileX = static_cast<int>(worldX / tileSize);
    int tileY = static_cast<int>((worldY - mapOffsetY) / tileSize);

    if (tileY >= 0 && tileY < static_cast<int>(mapData.size()))
    {
        if (tileX >= 0 && tileX < static_cast<int>(mapData[tileY].size()))
        {
            if (mapData[tileY][tileX] != 0)
            {
                int tileType = mapData[tileY][tileX];

                if (tileType == 1 || tileType == 3 || tileType == 4 || tileType == 5 || tileType == 6)
                {
                    tileType = 2;
                }

                int itemID = (tileType == TORCH_TILE)
                    ? torch
                    : 100 + tileType;

                float dropX = tileX * tileSize + 4.f;
                float dropY = tileY * tileSize + mapOffsetY + 4.f;

                droppedItem newItem;
                newItem.position = {dropX, dropY};
                newItem.itemID = itemID;

                newItem.item.setPosition(newItem.position);
                newItem.item.setSize({8.f, 8.f});

                if (tileType == TORCH_TILE)
                {
                    const ItemDef* def = ItemDatabase::get(torch);

                    if (def && def->texture)
                    {
                        newItem.item.setFillColor(sf::Color::White);
                        newItem.item.setTexture(def->texture);
                    }
                    else
                    {
                        newItem.item.setFillColor(sf::Color(255, 170, 60));
                    }
                    
                }
                else
                {
                    newItem.item.setFillColor(sf::Color::White);
                    newItem.item.setTexture(&tilesetTexture);
                    newItem.item.setTextureRect(getTileRect(tileType));
                }

                droppedItems.push_back(newItem);

                mapData[tileY][tileX] = 0;
                version++;
                return true;
            }
        }
    }
    return false;
}

// Picks up drops within 25 pixels when the inventory has room.
void map::checkItemPickup(sf::Vector2f playerPos, Inventory& inventory)
{
    float pickUpRange = 25.f;

    for (auto it = droppedItems.begin(); it != droppedItems.end(); )
    {
        sf::Vector2f diff = it->position - playerPos;
        float distance = std::sqrt(diff.x * diff.x + diff.y * diff.y);

        if (distance <= pickUpRange)
        {
            if (inventory.addItem(it->itemID, 1))
            {
                it = droppedItems.erase(it);
                continue;
            }
        }
        ++it;
    }
}

// Builds hills with Perlin noise, fills stone and ores, then carves caves.
void map::generateMap(int width, int height, int seed)
{
    mapData = std::vector<std::vector<int>>(height, std::vector<int>(width, 0));

    FastNoiseLite surfaceNoise;
    surfaceNoise.SetSeed(seed);
    surfaceNoise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    surfaceNoise.SetFrequency(0.015f);

    FastNoiseLite caveNoise;
    caveNoise.SetSeed(seed + 1);
    caveNoise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    caveNoise.SetFrequency(0.03f);

    int baseSurfaceY = 20;
    int maxHillHeight = 12;

    for (int x = 0; x < width; x++)
    {
        float noiseVal = surfaceNoise.GetNoise(static_cast<float>(x), 0.f);
        int surfaceY = baseSurfaceY + static_cast<int>(noiseVal * maxHillHeight);

        for (int y = 0; y < height; y++)
        {
            if (y < surfaceY)
            {
                mapData[y][x] = 0;
            }
            else if (y < surfaceY + 5)
            {
                mapData[y][x] = 2; 
            }
            else
            {
                int randVal = rand() % 100;

                if (randVal < 4)       mapData[y][x] = 11;
                else if (randVal < 8)  mapData[y][x] = 8;
                else if (randVal < 10) mapData[y][x] = 10;
                else if (randVal < 11 && y > surfaceY + 25) mapData[y][x] = 12;
                else                   mapData[y][x] = 9;
            }

            if (y > surfaceY + 5)
            {
                float caveVal = caveNoise.GetNoise(static_cast<float>(x), static_cast<float>(y));
                if (caveVal > 0.52f) 
                {
                    mapData[y][x] = 0;
                }
            }
        }
    }

    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            if (mapData[y][x] == 2) 
            {
                bool topIsAir   = (y > 0 && mapData[y - 1][x] == 0);
                bool leftIsAir  = (x > 0 && mapData[y][x - 1] == 0);
                bool rightIsAir = (x < width - 1 && mapData[y][x + 1] == 0);

                if (topIsAir)
                {
                    if (leftIsAir)       mapData[y][x] = 5; 
                    else if (rightIsAir) mapData[y][x] = 6; 
                    else                 mapData[y][x] = 1; 
                }
                else if (leftIsAir)  mapData[y][x] = 3; 
                else if (rightIsAir) mapData[y][x] = 4; 
            }
        }
    }

    version++;
}

// Tile id at a world point. Outside the grid reads as air.
int map::getTile(float worldX, float worldY)
{
    int tileX = static_cast<int>(worldX / tileSize);
    int tileY = static_cast<int>((worldY - mapOffsetY) / tileSize);

    if (tileY < 0 || tileY >= static_cast<int>(mapData.size())) return 0;
    if (tileX < 0 || tileX >= static_cast<int>(mapData[tileY].size())) return 0;
    return mapData[tileY][tileX];
}

// Tile id by column and row. Lighting uses this instead of world coordinates.
int map::tileAt(int tx, int ty) const
{
    if (ty < 0 || ty >= static_cast<int>(mapData.size())) return 0;
    if (tx < 0 || tx >= static_cast<int>(mapData[ty].size())) return 0;
    return mapData[ty][tx];
}

// Places tileType only in an empty cell, then bumps the lighting version.
bool map::placeTile(float worldX, float worldY, int tileType)
{
    int tileX = static_cast<int>(worldX / tileSize);
    int tileY = static_cast<int>((worldY - mapOffsetY) / tileSize);

    if (tileY < 0 || tileY >= static_cast<int>(mapData.size())) return false;
    if (tileX < 0 || tileX >= static_cast<int>(mapData[tileY].size())) return false;
    if (mapData[tileY][tileX] != 0) return false;

    mapData[tileY][tileX] = tileType;
    version++;
    return true;
}

// Axis-aligned bounds of the tile under a world point, used to avoid placing blocks on the player.
sf::FloatRect map::getTileBounds(float worldX, float worldY)
{
    int tileX = static_cast<int>(worldX / tileSize);
    int tileY = static_cast<int>((worldY - mapOffsetY) / tileSize);

    return {{tileX * tileSize, tileY * tileSize + mapOffsetY}, {tileSize, tileSize}};
}