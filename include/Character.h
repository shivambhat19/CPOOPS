#pragma once

#include "Element.h"
#include <memory>
#include <string>

namespace el {

enum class HeroClass {
    Warrior,
    Mage,
    Assassin,
    FrostKnight
};

enum class ActionType {
    NormalAttack,
    HeavyAttack,
    SpecialAbility,
    Defend,
    UsePotion
};

struct ActionResult {
    bool success = false;
    ActionType actionType = ActionType::NormalAttack;
    std::string actorName;
    std::string targetName;
    std::string actionName;
    std::string message;
    int damageDealt = 0;
    int burnTickDamage = 0;
    int healingDone = 0;
    bool wasCritical = false;
    bool elementalAdvantage = false;
    bool wasBlocked = false;
    bool appliedFreeze = false;
    bool appliedStun = false;
    bool appliedBurn = false;
    Element effectElement = Element::Dark;
};

/**
 * Abstract base class representing any combatant in Elemental Legends.
 * Demonstrates encapsulation, abstraction, inheritance, and runtime polymorphism.
 */
class Character {
public:
    Character(std::string name,
              int maxHp,
              int maxMana,
              int maxStamina,
              int attack,
              int defense,
              float critChance,
              Element element);

    virtual ~Character() = default;

    // Pure virtual interface defining polymorphic hero/enemy behavior
    virtual ActionResult performSpecialAbility(Character& target) = 0;
    virtual std::string getRoleName() const = 0;
    virtual std::string getSpecialName() const = 0;
    virtual std::string getSpecialDescription() const = 0;
    virtual int getSpecialManaCost() const = 0;
    virtual int getSpecialCooldownMax() const = 0;
    virtual std::string getSpriteKey() const = 0;
    virtual std::unique_ptr<Character> clone() const = 0;

    // Virtual combat actions (can be overridden by specialized subclasses)
    virtual ActionResult performNormalAttack(Character& target);
    virtual ActionResult performHeavyAttack(Character& target);
    virtual ActionResult defend();
    virtual int receiveDamage(int rawDamage,
                              Element attackerElement,
                              bool& outCritical,
                              bool& outElementalAdvantage,
                              bool& outWasBlocked,
                              bool isCritical = false,
                              float defensePenetration = 0.0f);

    // Resource and status turn lifecycle
    void heal(int amount);
    void restoreMana(int amount);
    void restoreStamina(int amount);
    bool spendMana(int amount);
    bool spendStamina(int amount);

    void resetForNewBattle();
    void beginTurn();
    void endTurn();
    ActionResult processBurnTick();

    // Progression (used in Story and Survival modes)
    virtual void applyLevelUpBonuses(int newLevel);
    void upgradeAttack(int delta);
    void upgradeDefense(int delta);
    void upgradeMaxHp(int delta);
    void setHpForWaveCarryover(int hp);

    // Status setters
    void setDefending(bool defending);
    void applyFortify(float reductionBonus, int turns);
    void applyFrozen(int turns);
    void applyStunned(int turns);
    void applyBurn(int damagePerTurn, int turns);
    bool consumeControlSkip(std::string& outMessage, bool& outWasFrozen, bool& outWasStunned);
    void clearCrowdControl();

    // Constants
    static constexpr int HEAVY_STAMINA_COST = 30;
    static constexpr int HEAVY_COOLDOWN_MAX = 1;

    // Encapsulated accessors
    const std::string& getName() const { return m_name; }
    int getHp() const { return m_hp; }
    int getMaxHp() const { return m_maxHp; }
    int getMana() const { return m_mana; }
    int getMaxMana() const { return m_maxMana; }
    int getStamina() const { return m_stamina; }
    int getMaxStamina() const { return m_maxStamina; }
    int getAttack() const { return m_attack; }
    int getDefense() const { return m_defense; }
    float getCritChance() const { return m_critChance; }
    Element getElement() const { return m_element; }
    int getLevel() const { return m_level; }

    bool isAlive() const { return m_hp > 0; }
    bool isDefending() const { return m_isDefending; }
    bool isFrozen() const { return m_frozenTurns > 0; }
    bool isStunned() const { return m_stunnedTurns > 0; }
    bool isBurned() const { return m_burnTurns > 0; }
    int getFrozenTurns() const { return m_frozenTurns; }
    int getStunnedTurns() const { return m_stunnedTurns; }
    int getBurnTurns() const { return m_burnTurns; }
    int getSpecialCooldown() const { return m_specialCooldown; }
    int getHeavyCooldown() const { return m_heavyCooldown; }

    bool canUseHeavyAttack() const;
    bool canUseSpecial() const;

protected:
    int calculateBaseDamage(float multiplier, bool& outCritical, float bonusCritChance = 0.0f) const;
    void triggerSpecialCooldown();
    static float randomUnit();

    std::string m_name;
    int m_hp;
    int m_maxHp;
    int m_mana;
    int m_maxMana;
    int m_stamina;
    int m_maxStamina;
    int m_attack;
    int m_defense;
    float m_critChance;
    Element m_element;
    int m_level = 1;

    bool m_isDefending = false;
    float m_fortifyBonus = 0.0f;
    int m_fortifyTurns = 0;

    int m_specialCooldown = 0;
    int m_heavyCooldown = 0;

    int m_frozenTurns = 0;
    int m_stunnedTurns = 0;
    int m_burnTurns = 0;
    int m_burnDamage = 0;
};

} // namespace el
