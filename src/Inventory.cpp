#include "Inventory.h"
#include "Character.h"

#include <algorithm>

namespace el {

Item::Item(std::string name, std::string description, int valueCoins)
    : m_name(std::move(name))
    , m_description(std::move(description))
    , m_valueCoins(std::max(0, valueCoins)) {}

Potion::Potion(int healAmount)
    : Item("Crimson Potion", "Restores health in battle.", 25)
    , m_healAmount(std::max(1, healAmount)) {}

bool Potion::use(Character& target, std::string& outMessage) {
    if (!target.isAlive()) {
        outMessage = "Cannot heal a fallen hero!";
        return false;
    }
    if (target.getHp() >= target.getMaxHp()) {
        outMessage = "HP is already full!";
        return false;
    }

    const int before = target.getHp();
    // Scale slightly with hero max HP while keeping potion healing bounded and consistent
    const int effectiveHeal = std::max(m_healAmount, static_cast<int>(target.getMaxHp() * 0.42f));
    target.heal(effectiveHeal);
    const int actual = target.getHp() - before;

    outMessage = target.getName() + " restored +" + std::to_string(actual) + " HP!";
    return true;
}

std::unique_ptr<Item> Potion::clone() const {
    return std::make_unique<Potion>(*this);
}

Inventory::Inventory() {
    resetDefault();
}

Inventory::Inventory(const Inventory& other)
    : m_coins(other.m_coins) {
    m_items.reserve(other.m_items.size());
    for (const auto& item : other.m_items) {
        if (item) {
            m_items.push_back(item->clone());
        }
    }
}

Inventory& Inventory::operator=(const Inventory& other) {
    if (this == &other) {
        return *this;
    }
    m_items.clear();
    m_items.reserve(other.m_items.size());
    for (const auto& item : other.m_items) {
        if (item) {
            m_items.push_back(item->clone());
        }
    }
    m_coins = other.m_coins;
    return *this;
}

void Inventory::resetDefault() {
    m_items.clear();
    m_coins = 0;
    addPotion(3, 65);
}

void Inventory::addPotion(int count, int healAmount) {
    for (int i = 0; i < count; ++i) {
        m_items.push_back(std::make_unique<Potion>(healAmount));
    }
}

bool Inventory::usePotion(Character& target, std::string& outMessage, int& outHealed) {
    outHealed = 0;
    for (auto it = m_items.begin(); it != m_items.end(); ++it) {
        if (dynamic_cast<Potion*>(it->get()) != nullptr) {
            const int before = target.getHp();
            if (!(*it)->use(target, outMessage)) {
                return false;
            }
            outHealed = target.getHp() - before;
            m_items.erase(it);
            return true;
        }
    }
    outMessage = "No Potions left!";
    return false;
}

int Inventory::getPotionCount() const {
    int count = 0;
    for (const auto& item : m_items) {
        if (dynamic_cast<const Potion*>(item.get()) != nullptr) {
            ++count;
        }
    }
    return count;
}

int Inventory::getNextPotionHealAmount() const {
    for (const auto& item : m_items) {
        if (const auto* pot = dynamic_cast<const Potion*>(item.get())) {
            return pot->getHealAmount();
        }
    }
    return 65;
}

void Inventory::addCoins(int amount) {
    if (amount > 0) {
        m_coins += amount;
    }
}

bool Inventory::spendCoins(int amount) {
    if (amount <= 0 || m_coins < amount) {
        return false;
    }
    m_coins -= amount;
    return true;
}

} // namespace el
