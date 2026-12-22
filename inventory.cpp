// Inventory storage, drag-and-drop, the hotbar, and the open bag panel.
// Inventory and inventorySlot are declared in inventory.h.

#include "inventory.h"
#include <iostream>
#include <string>

#include "item.h"
#include "ui_common.h"
#include <algorithm>

using namespace std;

namespace
{
    constexpr float UI_SCALE = 2.2f;

    constexpr float SLOT_TEX_SIZE = 16.f;

    constexpr float SLOT_PITCH = 17.f;

    constexpr float GRID_X   = 40.f;
    constexpr float GRID_Y   = 4.f;
    constexpr float HOTBAR_X = 40.f;
    constexpr float HOTBAR_Y = 83.f;
    constexpr float SIDE_X   = 12.f;
    constexpr float SIDE_Y   = 4.f;
    constexpr float EXTRA_Y  = 83.f;

    constexpr int HOTBAR_COUNT = 4;

    constexpr bool DEBUG_SLOTS = false;

    // Pins the bag to the top-right of the screen view.
    sf::Vector2f computeInventoryPosition(const sf::View& view, const sf::Sprite& sprite)
    {
        sf::Vector2f center = view.getCenter();
        sf::Vector2f size = view.getSize();
        float spriteWidth = sprite.getGlobalBounds().size.x;

        return { center.x + (size.x / 2.f) - spriteWidth - 16.f,
                 center.y - (size.y / 2.f) + 20.f };
    }

    // Stack limit from the item definition, or 99 if the id is unknown.
    int maxStackOf(int itemID)
    {
        const ItemDef* def = ItemDatabase::get(itemID);
        return def ? def->maxStack : 99;
    }
}

// 25 slots: 4 hotbar, 16 in the main grid, and 5 along the side of the texture.
Inventory::Inventory() : inventorySprite(inventoryTexture)
{
    slots.resize(25);

    if (!inventoryTexture.loadFromFile("assets/inventory/Inventory.png"))
    {
        cout << "Nie udalo sie wczytac tekstury inventory!" << endl;
    }
    else
    {
        inventoryTexture.setSmooth(false);
        inventorySprite.setTexture(inventoryTexture);
        inventorySprite.setTextureRect(sf::IntRect({440, 0}, {111, 107}));
        inventorySprite.setScale({UI_SCALE, UI_SCALE});
        inventorySprite.setOrigin({0.f, 0.f});
    }

    if (!font.openFromFile("assets/font/ARIAL.TTF"))
    {
        cout << "Brak pliku czcionki assets/font/ARIAL.TTF" << endl;
    }
    else
    {
        fontLoaded = true;
    }

    selectorBox.setSize({ui::SLOT_SIZE, ui::SLOT_SIZE});
    selectorBox.setFillColor(sf::Color::Transparent);
    selectorBox.setOutlineColor(sf::Color::White);
    selectorBox.setOutlineThickness(2.5f);

    float totalWidth = (4 * ui::SLOT_SIZE) + (3 * ui::SLOT_PAD) + 12.f;
    backgroundBar.setSize({totalWidth, ui::SLOT_SIZE + 12.f});
    backgroundBar.setFillColor(sf::Color(20, 18, 24, 200));
    backgroundBar.setOutlineColor(sf::Color(60, 55, 70));
    backgroundBar.setOutlineThickness(1.5f);
}

// Font shared with the crafting tooltips. Null if the font file failed to load.
const sf::Font* Inventory::getFont() const
{
    return fontLoaded ? &font : nullptr;
}

// Maps a slot index onto the inventory texture: hotbar, grid, then the side column.
sf::Vector2f Inventory::getSlotPosition(int index, sf::Vector2f invPos) const
{
    const float s = UI_SCALE;

    if (index >= 0 && index < 4)
    {
        return { invPos.x + (HOTBAR_X + index * SLOT_PITCH) * s,
                 invPos.y + HOTBAR_Y * s };
    }
    else if (index >= 4 && index < 20)
    {
        int gridIdx = index - 4;
        int col = gridIdx % 4;
        int row = gridIdx / 4;
        return { invPos.x + (GRID_X + col * SLOT_PITCH) * s,
                 invPos.y + (GRID_Y + row * SLOT_PITCH) * s };
    }
    else if (index >= 20 && index < 24)
    {
        int row = index - 20;
        return { invPos.x + SIDE_X * s,
                 invPos.y + (SIDE_Y + row * SLOT_PITCH) * s };
    }
    else if (index == 24)
    {
        return { invPos.x + SIDE_X * s, invPos.y + EXTRA_Y * s };
    }

    return { 0.f, 0.f };
}

// Slot under the mouse, or -1.
int Inventory::slotIndexAt(sf::Vector2f mousePos, sf::Vector2f invPos) const
{
    const float slotSize = SLOT_TEX_SIZE * UI_SCALE;

    for (int i = 0; i < static_cast<int>(slots.size()); i++)
    {
        sf::FloatRect bounds(getSlotPosition(i, invPos), {slotSize, slotSize});
        if (bounds.contains(mousePos)) return i;
    }
    return -1;
}

// Fills matching stacks in [begin, end), then empty slots. Returns the leftover count.
int Inventory::fillRange(int itemID, int amount, int begin, int end, int durability)
{
    int maxStack = maxStackOf(itemID);
    
    const ItemDef* def = ItemDatabase::get(itemID);
    int defaultDurability = durability;
    if (defaultDurability <= 0 && def && def->maxDurability > 0)
    {
        defaultDurability = def->maxDurability; 
    }

    for (int i = begin; i < end && amount > 0; i++)
    {
        inventorySlot& s = slots[i];
        if (s.itemID == itemID && s.amount < maxStack)
        {
            int add = std::min(maxStack - s.amount, amount);
            s.amount += add;
            amount -= add;
        }
    }

    for (int i = begin; i < end && amount > 0; i++)
    {
        inventorySlot& s = slots[i];
        if (s.itemID == 0)
        {
            int add = std::min(maxStack, amount);
            s.itemID = itemID;
            s.amount = add;
            s.durability = defaultDurability; 
            amount -= add;
        }
    }

    return amount;
}


// Shift-click: move a hotbar stack into the bag, or a bag stack onto the hotbar.
void Inventory::quickMove(int index)
{
    inventorySlot& from = slots[index];
    if (from.itemID == 0) return;

    int total = static_cast<int>(slots.size());
    int begin = (index < HOTBAR_COUNT) ? HOTBAR_COUNT : 0;
    int end   = (index < HOTBAR_COUNT) ? total : HOTBAR_COUNT;

    int left = fillRange(from.itemID, from.amount, begin, end, from.durability);
    from.amount = left;
    if (left == 0) from = inventorySlot{};
}

// Drops the held cursor stack back into any slot that can take it.
void Inventory::returnCursorItem()
{
    if (cursorItem.itemID == 0) return;

    cursorItem.amount = fillRange(cursorItem.itemID, cursorItem.amount, 0,
                                  static_cast<int>(slots.size()), cursorItem.durability);
    if (cursorItem.amount == 0) cursorItem = inventorySlot{};
}

// True only when the whole amount fit somewhere in the bag.
bool Inventory::addItem(int itemID, int amount)
{
    return fillRange(itemID, amount, 0, static_cast<int>(slots.size())) == 0;
}

// Total amount of itemID across every slot. Crafting uses this.
int Inventory::countItem(int itemID) const
{
    int total = 0;
    for (const auto& slot : slots)
    {
        if (slot.itemID == itemID) total += slot.amount;
    }
    return total;
}

// Subtracts amount of itemID, emptying slots that hit zero.
void Inventory::removeItem(int itemID, int amount)
{
    for (auto& slot : slots)
    {
        if (slot.itemID != itemID) continue;

        int take = std::min(slot.amount, amount);
        slot.amount -= take;
        amount -= take;

        if (slot.amount == 0) slot = inventorySlot{};
        if (amount == 0) return;
    }
}

// The hotbar stack the player is holding. main uses this for mining, placing, and damage.
inventorySlot Inventory::getSelectedItem() const
{
    return slots[selectedSlot];
}

// Consumes amount from the selected hotbar slot (food, placed blocks).
bool Inventory::useSelectedItem(int amount)
{
    if (slots[selectedSlot].itemID != 0)
    {
        slots[selectedSlot].amount -= amount;
        if (slots[selectedSlot].amount <= 0)
        {
            slots[selectedSlot] = inventorySlot{};
        }
        return true;
    }
    return false;
}

// Loses durability on the held tool or weapon. The item breaks at zero.
void Inventory::damageSelectedItem(int amount)
{
    inventorySlot& s = slots[selectedSlot];
    if (s.itemID == 0) return;

    const ItemDef* def = ItemDatabase::get(s.itemID);
    if (!def || def->maxDurability <= 0) return;

    if (s.durability <= 0) s.durability = def->maxDurability;
    s.durability -= amount;

    if (s.durability <= 0) s = inventorySlot{};
}

// Opens the bag, or closes it and returns anything still on the cursor.
void Inventory::toggle()
{
    if (isOpen) returnCursorItem();
    isOpen = !isOpen;
}

// True while the full bag (and the crafting panel) should be visible.
bool Inventory::getIsOpen() const
{
    return isOpen;
}

// Keys 1-4 select a hotbar slot. Other indexes are ignored.
void Inventory::selectSlot(int index)
{
    if (index >= 0 && index < 4)
    {
        selectedSlot = index;
    }
}

// Left click picks up, places, merges, or swaps stacks. Shift-click quick-moves.
void Inventory::handleMouseClick(sf::Vector2f mousePos, sf::RenderWindow& window)
{
    if (!isOpen) return;

    sf::Vector2f invPos = computeInventoryPosition(window.getView(), inventorySprite);
    int idx = slotIndexAt(mousePos, invPos);
    if (idx == -1) return;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift))
    {
        if (cursorItem.itemID == 0) quickMove(idx);
        return;
    }

    inventorySlot& slot = slots[idx];

    if (cursorItem.itemID == 0)
    {
        // podnies caly stack
        if (slot.itemID != 0)
        {
            cursorItem = slot;
            slot = inventorySlot{};
        }
    }
    else if (slot.itemID == 0)
    {
        slot = cursorItem;
        cursorItem = inventorySlot{};
    }
    else if (slot.itemID == cursorItem.itemID)
    {
        int room = maxStackOf(slot.itemID) - slot.amount;
        int add = std::min(room, cursorItem.amount);
        if (add > 0)
        {
            slot.amount += add;
            cursorItem.amount -= add;
            if (cursorItem.amount == 0) cursorItem = inventorySlot{};
        }
    }
    else
    {
        std::swap(slot, cursorItem);
    }
}

// Right click splits one item off a stack, or places one item from the cursor.
void Inventory::handleRightClick(sf::Vector2f mousePos, sf::RenderWindow& window)
{
    if (!isOpen) return;

    sf::Vector2f invPos = computeInventoryPosition(window.getView(), inventorySprite);
    int idx = slotIndexAt(mousePos, invPos);
    if (idx == -1) return;

    inventorySlot& slot = slots[idx];

    if (cursorItem.itemID == 0)
    {
        if (slot.itemID == 0) return;

        int take = (slot.amount + 1) / 2;
        cursorItem.itemID = slot.itemID;
        cursorItem.amount = take;
        cursorItem.durability = slot.durability;

        slot.amount -= take;
        if (slot.amount == 0) slot = inventorySlot{};
        return;
    }

    if (slot.itemID == 0)
    {
        slot.itemID = cursorItem.itemID;
        slot.amount = 1;
        slot.durability = cursorItem.durability;
    }
    else if (slot.itemID == cursorItem.itemID && slot.amount < maxStackOf(slot.itemID))
    {
        slot.amount++;
    }
    else
    {
        return;
    }

    cursorItem.amount--;
    if (cursorItem.amount == 0) cursorItem = inventorySlot{};
}

// Always draws the hotbar. Draws the full bag and the cursor stack only while open.
void Inventory::draw(sf::RenderWindow& window)
{
    sf::View currentView = window.getView();
    sf::Vector2f center = currentView.getCenter();
    sf::Vector2f size = currentView.getSize();
    const sf::Font* f = getFont();

    if (!isOpen)
    {
        float slotSize = ui::SLOT_SIZE;
        float padding = ui::SLOT_PAD;
        float totalSlotsWidth = (4 * slotSize) + (3 * padding);
        float startX = center.x - (totalSlotsWidth / 2.f);
        float startY = center.y + (size.y / 2.f) - slotSize - 18.f;

        backgroundBar.setPosition({startX - 6.f, startY - 6.f});
        window.draw(backgroundBar);

        for (int i = 0; i < HOTBAR_COUNT; i++)
        {
            sf::Vector2f pos(startX + i * (slotSize + padding), startY);

            ui::drawSlot(window, pos, slotSize);

            if (slots[i].itemID != 0)
            {
                ui::drawItemIcon(window, slots[i].itemID, pos, slotSize);
                ui::drawAmount(window, f, slots[i].amount, pos, slotSize);
                ui::drawDurability(window, slots[i].itemID, slots[i].durability, pos, slotSize);
            }

            if (i == selectedSlot)
            {
                selectorBox.setPosition(pos);
                window.draw(selectorBox);
            }
        }
    }

    if (isOpen)
    {
        sf::Vector2f invPos = computeInventoryPosition(currentView, inventorySprite);

        inventorySprite.setPosition(invPos);
        window.draw(inventorySprite);

        const float slotWidth = SLOT_TEX_SIZE * UI_SCALE;

        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window), currentView);
        int hovered = slotIndexAt(mousePos, invPos);

        for (size_t i = 0; i < slots.size(); i++)
        {
            if (slots[i].itemID != 0)
            {
                sf::Vector2f slotPos = getSlotPosition(static_cast<int>(i), invPos);
                ui::drawItemIcon(window, slots[i].itemID, slotPos, slotWidth);
                ui::drawAmount(window, f, slots[i].amount, slotPos, slotWidth);
                ui::drawDurability(window, slots[i].itemID, slots[i].durability, slotPos, slotWidth);
            }
        }

        if (hovered != -1)
        {
            ui::drawHover(window, getSlotPosition(hovered, invPos), slotWidth);
        }

        if constexpr (DEBUG_SLOTS)
        {
            for (size_t i = 0; i < slots.size(); i++)
            {
                sf::RectangleShape dbg({slotWidth, slotWidth});
                dbg.setPosition(getSlotPosition(static_cast<int>(i), invPos));
                dbg.setFillColor(sf::Color::Transparent);
                dbg.setOutlineColor(sf::Color::Red);
                dbg.setOutlineThickness(1.f);
                window.draw(dbg);
            }
        }

        if (hovered != -1 && cursorItem.itemID == 0 && slots[hovered].itemID != 0)
        {
            const ItemDef* def = ItemDatabase::get(slots[hovered].itemID);
            if (def)
            {
                string tip = def->name;
                if (def->maxDurability > 0)
                {
                    int d = slots[hovered].durability > 0 ? slots[hovered].durability : def->maxDurability;
                    tip += "\nWytrzymalosc: " + to_string(d) + "/" + to_string(def->maxDurability);
                }
                ui::drawTooltip(window, f, tip, mousePos);
            }
        }

        if (cursorItem.itemID != 0)
        {
            sf::Vector2f topLeft = mousePos - sf::Vector2f(slotWidth / 2.f, slotWidth / 2.f);
            ui::drawItemIcon(window, cursorItem.itemID, topLeft, slotWidth);
            ui::drawAmount(window, f, cursorItem.amount, topLeft, slotWidth);
            ui::drawDurability(window, cursorItem.itemID, cursorItem.durability, topLeft, slotWidth);
        }
    }
}