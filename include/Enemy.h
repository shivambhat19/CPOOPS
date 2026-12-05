#pragma once

#include "Character.h"
#include <memory>
#include <string>

namespace el {

struct BattleContext {
    float playerHpRatio = 1.0f;
    float enemyHpRatio = 1.0f;
    float playerDefendFrequency = 0.0f;
    int consecutivePlayerDefends = 0;
    int turnNumber = 1;
};

enum class EnemyType {
    EarthGolem,
    StormDrake,
    FireDemon,
    IceWraith
};

class Enemy : public Character {
public:
    Enemy(std::string name,
          int maxHp,
          int maxMana,
          int maxStamina,
          int attack,
          int defense,
          float critChance,
          Element element,
          std::string specialName,
          std::string spriteKey,
          int xpReward,
          int coinReward);

    ~Enemy() override = default;

    // Rule-based AI decision maker (overridden by Boss)
    virtual ActionType decideAction(const BattleContext& ctx) const;

    ActionResult performSpecialAbility(Character& target) override;
    std::string getRoleName() const override { return "Monster"; }
    std::string getSpecialName() const override { return m_specialName; }
    std::string getSpecialDescription() const override { return "Unleashes an elemental monster strike."; }
    int getSpecialManaCost() const override { return 30; }
    int getSpecialCooldownMax() const override { return 3; }
    std::string getSpriteKey() const override { return m_spriteKey; }
    std::unique_ptr<Character> clone() const override;

    int getXpReward() const { return m_xpReward; }
    int getCoinReward() const { return m_coinReward; }

    // Factory helpers for Story and Survival encounters
    static std::unique_ptr<Enemy> createStoryEnemy(int stageIndex);
    static std::unique_ptr<Enemy> createSurvivalEnemy(int waveNumber);

protected:
    std::string m_specialName;
    std::string m_spriteKey;
    int m_xpReward;
    int m_coinReward;
};

} // namespace el
