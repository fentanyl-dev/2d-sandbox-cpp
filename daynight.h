#pragma once
#include <SFML/Graphics.hpp>
#include <array>
#include <cmath>
#include <cstdint>

// Zapętlony zegar doby. time biegnie od 0 do 1 przez dayLength sekund.
// ambient() to odcień nieba, przez który Lighting mnoży świat.
// Noc (pierwsza i ostatnia piąta cyklu) sprawia, że wrogowie pojawiają się szybciej.
class DayNight
{
public:
    float dayLength = 240.f;   // sekundy jednego pełnego cyklu

    // Przesuwa zegar i zawija go do 0 po pełnej dobie.
    void update(float dt)
    {
        time += dt / dayLength;
        if (time >= 1.f) time -= 1.f;
    }

    // Prawda na ciemnych krańcach cyklu (przed świtem i po zmierzchu).
    bool isNight() const { return time < 0.2f || time > 0.8f; }

    // Przeskakuje zegar. t jest zawijane do 0..1. Klawisz T używa tego, żeby przeskoczyć czas.
    void setTime(float t)
    {
        time = std::fmod(t, 1.f);
        if (time < 0.f) time += 1.f;
    }

    // Pozycja w cyklu, 0..1.
    float getTime() const { return time; }

    // Kolor nieba mieszany między klatkami kluczowymi poniżej (nocny błękit, świt, białe południe, zmierzch).
    sf::Color ambient() const
    {
        struct Key { float t; sf::Color c; };
        static const std::array<Key, 7> keys = {{
            {0.00f, sf::Color(50, 60, 120)},   
            {0.20f, sf::Color(60, 70, 130)},    
            {0.27f, sf::Color(255, 180, 140)},  
            {0.35f, sf::Color(255, 255, 255)},  
            {0.65f, sf::Color(255, 255, 255)},
            {0.75f, sf::Color(255, 150, 110)},  
            {0.85f, sf::Color(50, 60, 120)},
        }};

        for (size_t i = 0; i < keys.size(); i++)
        {
            const Key& a = keys[i];
            const Key& b = keys[(i + 1) % keys.size()];
            float bt = (i + 1 < keys.size()) ? b.t : 1.f;
            if (time >= a.t && time <= bt)
            {
                float k = (time - a.t) / (bt - a.t);
                return lerp(a.c, b.c, k);
            }
        }
        return sf::Color::White;
    }

    // Pełnoekranowa nakładka mnożąca. Gra rysuje Lighting zamiast tego.
    void draw(sf::RenderWindow& window) const
    {
        sf::RectangleShape overlay(window.getDefaultView().getSize());
        overlay.setFillColor(ambient());

        sf::RenderStates states;
        states.blendMode = sf::BlendMultiply;
        window.draw(overlay, states);
    }

private:
    float time = 0.3f;   // start chwilę po świcie, żeby świat zaczynał się w dzień

    // Liniowe mieszanie dwóch kolorów. k równe 0 to a, k równe 1 to b.
    static sf::Color lerp(sf::Color a, sf::Color b, float k)
    {
        return sf::Color(
            static_cast<std::uint8_t>(a.r + (b.r - a.r) * k),
            static_cast<std::uint8_t>(a.g + (b.g - a.g) * k),
            static_cast<std::uint8_t>(a.b + (b.b - a.b) * k)
        );
    }
};