#pragma once

#include <algorithm>
#include <iostream>
using namespace std;

// Życie i mana gracza. main.cpp trzyma jeden taki obiekt i podaje go
// wrogom (obrażenia od kontaktu) oraz interfejsowi.
class stats
{
    public:
        float health = 100;
        float maxHealth = 100;
        float mana = 100;
        float maxMana = 100;
        float manaRegen = 5;          // mana odnawiana na sekundę

        // Obcina życie do zera. Nie obsługuje odrodzenia; robi to main.cpp.
        void takeDamage(float amount) {health = max(0.f, health - amount); }
        // Obcina życie do maxHealth.
        void heal(float amount) {health = min(maxHealth, health + amount); }

        // Wydaje manę, gdy jej starcza. W przeciwnym razie zwraca false i nic nie zmienia.
        bool useMana(float cost)
        {
            if (mana < cost) return false;
            mana -= cost;
            return true;
        }
        
        // Odnawia manę w czasie. Wywołać raz na klatkę z deltą czasu.
        void update(float dt) { mana = min(maxMana, mana + manaRegen * dt); }
        bool isDead() const {return health <= 0.f; }
};
