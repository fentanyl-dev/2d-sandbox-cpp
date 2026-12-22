#ifndef DECORATION_H
#define DECORATION_H
#include <SFML/Graphics.hpp>

// Który wycinek arkusza dekoracji pokazać.
// To tylko sceneria: nie koliduje i nie upuszcza przedmiotów.
enum class DecorationType
{
    treeLarge,
    treeMedium,
    treeSmall,
    barrel,
    crate,
    singpost
};

// Jeden nieinteraktywny rekwizyt postawiony na powierzchni terenu.
class Decoration
{
    private:
        sf::Sprite sprite;
    public:
        // Wycina z tekstury prostokąt dla type i kotwiczy sprite na ziemi w position.
        Decoration(const sf::Texture& texture, DecorationType type, sf::Vector2f position);
        void draw(sf::RenderWindow& window) const;
};

#endif 
