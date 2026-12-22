// Player movement, collision, and sprite animation.
// The player class itself is declared in player.h.

#include "player.h"
#include <iostream>

using namespace std;

// Loads idle, walk, and attack sheets, then sizes the hitbox.
player::player(map* worldMap):playerSprite(playerTexture)
{
    this->worldMap = worldMap;

    if (!playerTexture.loadFromFile("assets/player/idle/Soldier_Idle.png"))
    {
        cout << "Nie udalo sie wczytac tekstury postaci!";
    }

    if (!walkTexture.loadFromFile("assets/player/walking/Soldier_Walk.png"))
    {
        cout << "Nie udalo sie wczytac tekstury chodzenia postaci!";
    }

    if (!attackTexture.loadFromFile("assets/player/attack/Soldier_Attack01.png"))
    {
        cout << "Nie udalo sie wczytac tekstru ataku postaci";
    }
    

    hitbox.setSize({16.f, 32.f});
    hitbox.setPosition({100.f, 100.f});

    playerSprite.setTexture(walkTexture);
    playerSprite.setTextureRect(sf::IntRect({0, 0}, {100,100}));

    playerSprite.setPosition({475.f, 300.f});

    playerSprite.setOrigin({50.f, 57.f}); 

    playerSprite.setScale({1.f, 1.f});

     onGround = true;
     velocityY = 0.f;

     playerTexture.setSmooth(false);
     walkTexture.setSmooth(false);
     attackTexture.setSmooth(false);

     updateSpritePosition();

}

// Draws the current animation frame. The hitbox itself stays invisible.
void player::draw(sf::RenderWindow& window)
{
    window.draw(playerSprite);

}

// Steps left or right when the tile just ahead of the hitbox is empty.
void player::move()
{
    isWalking = false;

    float playerCenterY = hitbox.getPosition().y + hitbox.getSize().y / 2.f;

    float playerRight = hitbox.getPosition().x + hitbox.getSize().x;

    float playerLeft = hitbox.getPosition().x - 1.f;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
    {
        if (!worldMap->isSolid(playerRight,playerCenterY))
        {
            hitbox.move({5.f, 0.f});
            isWalking = true;
            facingRight = true;
        }
    }

    else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
    {
        if (!worldMap->isSolid(playerLeft, playerCenterY))
        {
            hitbox.move({-5.f, 0.f});
            isWalking = true;
            facingRight = false;
        }
    }
    updateSpritePosition();

    if (isAttacking)
    {
        animateAttack();
    }
    else
    {
        animateWalk();
    }
    
}

// Jump only works while onGround is true, so the player cannot jump in mid-air.
void player::jump()
{

    if (onGround)
    {
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space))
        {
            velocityY = -7.f;
            onGround = false;
        }
    }
    
}

// Applies gravity, stops the player on a ceiling, and lands them on solid tiles.
void player::gravity()
{
    velocityY += 0.5f;

    hitbox.move({0.f, velocityY});

    sf::Vector2f pos  = hitbox.getPosition();
    sf::Vector2f size = hitbox.getSize();

    if (velocityY < 0.f)
    {
        float headY  = pos.y;
        float leftX  = pos.x + 1.f;
        float rightX = pos.x + size.x - 1.f;

        if (worldMap->isSolid(leftX, headY) || worldMap->isSolid(rightX, headY))
        {
            float tileBottom = worldMap->getGroundY(pos.x + size.x / 2.f, headY) + 16.f;

            hitbox.setPosition({pos.x, tileBottom});
            velocityY = 0.f;
        }
    }

    float playerCenterX = hitbox.getPosition().x + size.x / 2.f;
    float playerBottom  = hitbox.getPosition().y + size.y + 1;

    if (velocityY > 0 && worldMap->isSolid(playerCenterX, playerBottom))
    {
        float groundY = worldMap->getGroundY(playerCenterX, playerBottom);

        hitbox.setPosition({
            hitbox.getPosition().x,
            groundY - size.y
        });

        velocityY = 0.f;
        onGround = true;
    }

    updateSpritePosition();
}

// Places the sprite on the hitbox and flips it to match facingRight.
void player::updateSpritePosition()
{
    playerSprite.setPosition({hitbox.getPosition().x + hitbox.getSize().x / 2.f, hitbox.getPosition().y + hitbox.getSize().y});
}

// Advances the walk sheet while the player is moving on the ground.
void player::animateWalk()
{
    if (!isWalking)
    {
        animateIdle();
        return;
    }

    if (animationClock.getElapsedTime().asSeconds() >= 0.1f)
    {
        currentFrame++;

        if (currentFrame >= 8)
        {
            currentFrame = 0;
        }

        playerSprite.setTexture(walkTexture);

        playerSprite.setTextureRect(
            sf::IntRect({currentFrame * 100, 0}, {100, 100})
        );

        animationClock.restart();

        if (facingRight)
        {
            playerSprite.setScale({1.f, 1.f});
        }
        else 
        {
            playerSprite.setScale({-1.f, 1.f});
        }
    }
}

// Plays the idle sheet when the player is standing still.
void player::animateIdle()
{
    if (animationClock.getElapsedTime().asSeconds() >= 0.1f)
    {
        currentFrame++;
        if (currentFrame >= 6)
        {
            currentFrame = 0;
        }

        playerSprite.setTexture(playerTexture);

        playerSprite.setTextureRect(sf::IntRect({currentFrame * 100, 0}, {100, 100}));

        animationClock.restart();
    }
    
}

// Steps through the attack sheet, then clears isAttacking on the last frame.
void player::animateAttack()
{
    if (animationClock.getElapsedTime().asSeconds() >= 0.1f)
    {
        attackFrame++;

        if (attackFrame >= 6)
        {
            attackFrame = 0;
            isAttacking = false;
            return;
        }

        playerSprite.setTexture(attackTexture);

        playerSprite.setTextureRect(sf::IntRect({attackFrame * 100, 0}, {100, 100}));

        animationClock.restart();
    }
    
}

// Starts an attack. Damage is applied by main, using getAttackBounds().
void player::attack()
{
    if (!isAttacking)
    {
        isAttacking = true;
        attackFrame = 0;
        animationClock.restart();

        playerSprite.setTexture(attackTexture);
        playerSprite.setTextureRect(sf::IntRect({100, 0}, {100, 100}));
    }
    
}

// Returns the center of the hitbox.
sf::Vector2f player::getPosition()
{
    return 
    {
        hitbox.getPosition().x + hitbox.getSize().x / 2.f,
        hitbox.getPosition().y + hitbox.getSize().y / 2.f
    };
}

// Moves the hitbox to newPos and snaps the sprite to match.
void player::setPosition(sf::Vector2f newPos)
{
    hitbox.setPosition(newPos);
    updateSpritePosition();
}

// Hit area in front of the player, wider on the side they are facing.
sf::FloatRect player::getAttackBounds() const
{
    sf::Vector2f pos = hitbox.getPosition();
    sf::Vector2f size = hitbox.getSize();

    float attackWidth = 24.f;
    float attackHeight = size.y;
    float attackX = facingRight ? (pos.x + size.x) : (pos.x - attackWidth);
    float attackY = pos.y;

    return sf::FloatRect({attackX, attackY}, {attackWidth, attackHeight});
}

// World rectangle of the collision hitbox.
sf::FloatRect player::getBounds() const
{
    return hitbox.getGlobalBounds();
}