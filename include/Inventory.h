#pragma once

#include <memory>
#include <string>
#include <vector>

namespace el {

class Character;

/**
 * Abstract base Item class demonstrating inheritance and polymorphism in Inventory.
 */
class Item {
public:
    Item(std::string name, std::string description, int valueCoins);
    virtual ~Item() = default;

    virtual bool use(Character& target, std::string& outMessage) = 0;
    virtual std::unique_ptr<Item> clone() const = 0;

    const std::string& getName() const { return m_name; }
    const std::string& getDescription() const { return m_description; }
    int getValueCoins() const { return m_valueCoins; }

protected:
    std::string m_name;
    std::string m_description;
    int m_valueCoins;
};

/**
 * Healing Potion item restoring a bounded amount of HP.
 */
class Potion : public Item {
public:
    explicit Potion(int healAmount = 65);
    ~Potion() override = default;

    bool use(Character& target, std::string& outMessage) override;
    std::unique_ptr<Item> clone() const override;

    int getHealAmount() const { return m_healAmount; }

private:
    int m_healAmount;
};

/**
 * Manages player consumables, coins, and potions safely.
 */
class Inventory {
public:
    Inventory();
    Inventory(const Inventory& other);
    Inventory& operator=(const Inventory& other);
    Inventory(Inventory&&) noexcept = default;
    Inventory& operator=(Inventory&&) noexcept = default;
    ~Inventory() = default;

    void resetDefault();
    void addPotion(int count = 1, int healAmount = 65);
    bool usePotion(Character& target, std::string& outMessage, int& outHealed);
    int getPotionCount() const;
    int getNextPotionHealAmount() const;

    int getCoins() const { return m_coins; }
    void addCoins(int amount);
    bool spendCoins(int amount);

private:
    std::vector<std::unique_ptr<Item>> m_items;
    int m_coins = 0;
};

} // namespace el
