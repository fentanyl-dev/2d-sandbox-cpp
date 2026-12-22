#pragma once

#include <SFML/Graphics.hpp>
#include "map.h"

// Sterowana postać. Trzyma swój hitbox, animacje sprite'a
// i ruch po mapie kafelków podanej w konstruktorze.
class player
{
    private:
        sf::RectangleShape hitbox;   // prostokąt kolizji ze stałymi kafelkami
        sf::Texture playerTexture;   // arkusz bezczynności
        sf::Sprite playerSprite;
        sf::Texture walkTexture;     // arkusz chodu
        sf::Clock animationClock;
        sf::Texture attackTexture;   // arkusz ataku
        int currentFrame = 0;

        bool onGround;
        bool isWalking = false;
        bool facingRight = true;
        bool isAttacking = false;
        int attackFrame = 0;

        float velocityY;             // prędkość pionowa; grawitacja dodaje do niej co klatkę
        
        map* worldMap;               // świat używany do sprawdzania kolizji

    public:
        // Wczytuje arkusze sprite'ów i ustawia hitbox. worldMap nie przechodzi na własność.
        player(map* worldMap);

        // Przenosi hitbox (i sprite) bez nadawania prędkości.
        void setPosition(sf::Vector2f newPos);
        // Środek hitboxa, używany przez kamerę i AI wrogów.
        sf::Vector2f getPosition();
        // Prostokąt hitboxa w świecie.
        sf::FloatRect getBounds() const;
        // Prostokąt przed graczem, który może trafić wrogów podczas ataku.
        sf::FloatRect getAttackBounds() const;

        // Ruch w poziomie z A/D albo strzałek, blokowany przez stałe kafelki.
        void move();
        // Nadaje prędkość w górę, gdy gracz stoi na ziemi.
        void jump();
        // Nakłada grawitację, zatrzymuje o sufit i ląduje na stałych kafelkach.
        void gravity();
        void draw(sf::RenderWindow& window);

        // Ustawia początek sprite'a na hitboxie i kierunku, w którym postać patrzy.
        void updateSpritePosition();
        void animateWalk();
        void animateIdle();
        void animateAttack();
        // Zaczyna animację ataku, jeśli żadna jeszcze nie trwa.
        void attack();
};
