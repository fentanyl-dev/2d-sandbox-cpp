#pragma once
#include <SFML/Graphics.hpp>
#include "map.h"
#include "stats.h"

// Wrogi blob, który idzie w stronę gracza, spada z grawitacją
// i zadaje obrażenia przy kontakcie. Wszyscy wrogowie dzielą jedną teksturę.
class Enemy
{
private:
    sf::RectangleShape hitbox;
    static sf::Texture* enemyTexture;          // wspólna dla każdego Enemy
    static sf::Texture& getTexture();          // wczytuje arkusz bloba przy pierwszym użyciu
    sf::Sprite enemySprite;

    sf::RectangleShape healthBarBackground;
    sf::RectangleShape healthBarFill;
    float maxHp = 7.0f;

    map* worldMap;                             // do kolizji; nie jest własnością

    float hitFlashTimer = 0.f;                 // krótkie czerwone mignięcie po trafieniu

    float knockbackVelocityX = 0.f;            // odepchnięcie od gracza, który trafił

    float velocityY = 0.f;
    float speed = 1.5f;
    float hp = 7.0f;
    bool movingRight = true;
    bool onGround = false;

    bool textureLoaded = false;

    // Ustawia sprite i pasek życia na hitboxie.
    void updateSpritePosition();

public:
    Enemy(map* worldMap, sf::Vector2f startPos);

    // Goni playerPos, stosuje odrzut i grawitację oraz rani playerStats przy nachodzeniu.
    void update(sf::Vector2f playerPos, stats& playerStats);
    void draw(sf::RenderWindow& window);

    // Odejmuje życie, miga na czerwono i odpycha wroga od playerPos.
    void takeDamage(float amount, sf::Vector2f playerPos)
    {
        hp -= amount;
        hitFlashTimer = 0.15f;

        if (playerPos.x < hitbox.getPosition().x)
        {
            knockbackVelocityX = 14.0f;
        }
        else
        {
            knockbackVelocityX = -14.0f;
        }

        //velocityY = -7.0f;
    }

    bool isDead() const
    {
        return hp <= 0;
    }
    
    // Prostokąt w świecie używany przy sprawdzaniu trafienia atakiem.
    sf::FloatRect getBounds() const;

    // Zwalnia wspólną teksturę. Wywołać raz, gdy nie ma już żadnego Enemy.
    static void releaseTexture();
    
};
