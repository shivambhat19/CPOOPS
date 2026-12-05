#include "Enemy.h"
#include "Boss.h"

#include <algorithm>
#include <cmath>

namespace el {

Enemy::Enemy(std::string name,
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
             int coinReward)
    : Character(std::move(name), maxHp, maxMana, maxStamina, attack, defense, critChance, element)
    , m_specialName(std::move(specialName))
    , m_spriteKey(std::move(spriteKey))
    , m_xpReward(xpReward)
    , m_coinReward(coinReward) {}

ActionType Enemy::decideAction(const BattleContext& ctx) const {
    const float roll = randomUnit();

    // If player is low on HP, enemy becomes aggressive
    if (ctx.playerHpRatio < 0.35f) {
        if (canUseSpecial() && roll < 0.55f) {
            return ActionType::SpecialAbility;
        }
        if (canUseHeavyAttack() && roll < 0.85f) {
            return ActionType::HeavyAttack;
        }
        return ActionType::NormalAttack;
    }

    // If player defends frequently, break guard with Heavy Attack or Special
    if (ctx.consecutivePlayerDefends >= 2 || ctx.playerDefendFrequency >= 0.40f) {
        if (canUseHeavyAttack() && roll < 0.72f) {
            return ActionType::HeavyAttack;
        }
        if (canUseSpecial() && roll < 0.90f) {
            return ActionType::SpecialAbility;
        }
    }

    // Low HP: enemy sometimes defends to mitigate burst and recover energy
    if (ctx.enemyHpRatio < 0.35f && roll < 0.38f) {
        return ActionType::Defend;
    }

    // High HP: prefer normal attacks with occasional special/heavy mix
    if (canUseSpecial() && roll < 0.25f) {
        return ActionType::SpecialAbility;
    }
    if (canUseHeavyAttack() && roll < 0.45f) {
        return ActionType::HeavyAttack;
    }
    return ActionType::NormalAttack;
}

ActionResult Enemy::performSpecialAbility(Character& target) {
    ActionResult res;
    res.actionType = ActionType::SpecialAbility;
    res.actorName = m_name;
    res.targetName = target.getName();
    res.actionName = m_specialName;
    res.effectElement = m_element;

    if (m_specialCooldown > 0 || !spendMana(getSpecialManaCost())) {
        return performNormalAttack(target);
    }

    triggerSpecialCooldown();

    bool crit = false;
    const int raw = calculateBaseDamage(1.65f, crit, 0.08f);

    bool outCrit = false;
    bool outElemAdv = false;
    bool outBlocked = false;
    const int dealt = target.receiveDamage(raw, m_element, outCrit, outElemAdv, outBlocked, crit, 0.12f);

    res.success = true;
    res.damageDealt = dealt;
    res.wasCritical = outCrit;
    res.elementalAdvantage = outElemAdv;
    res.wasBlocked = outBlocked;

    if (m_element == Element::Fire) {
        target.applyBurn(std::max(5, m_attack / 4), 2);
        res.appliedBurn = true;
    }

    if (outBlocked) {
        res.message = "You blocked " + m_specialName + "!";
    } else if (outCrit) {
        res.message = m_name + " lands a Critical " + m_specialName + "!";
    } else {
        res.message = m_name + " unleashes " + m_specialName + "!";
    }
    return res;
}

std::unique_ptr<Character> Enemy::clone() const {
    return std::make_unique<Enemy>(*this);
}

std::unique_ptr<Enemy> Enemy::createStoryEnemy(int stageIndex) {
    switch (stageIndex) {
        case 0:
            return std::make_unique<Enemy>(
                "Thornback Golem", 135, 60, 90, 17, 13, 0.08f,
                Element::Earth, "Seismic Crush", "golem", 55, 40);
        case 1:
            return std::make_unique<Enemy>(
                "Tempest Drake", 155, 80, 100, 22, 11, 0.16f,
                Element::Lightning, "Storm Breath", "drake", 80, 55);
        case 2:
            return std::make_unique<Enemy>(
                "Cinder Executioner", 180, 90, 100, 26, 13, 0.14f,
                Element::Fire, "Inferno Cleave", "demon", 105, 70);
        case 3:
            return std::make_unique<Enemy>(
                "Glacial Revenant", 205, 105, 110, 27, 16, 0.15f,
                Element::Ice, "Frost Nova", "wraith", 135, 90);
        default:
            return std::make_unique<Boss>();
    }
}

std::unique_ptr<Enemy> Enemy::createSurvivalEnemy(int waveNumber) {
    const int wave = std::max(1, waveNumber);
    if (wave % 5 == 0) {
        auto boss = std::make_unique<Boss>();
        const float scale = 0.85f + static_cast<float>(wave / 5) * 0.22f;
        boss->upgradeMaxHp(static_cast<int>(boss->getMaxHp() * (scale - 1.0f)));
        boss->upgradeAttack(static_cast<int>(boss->getAttack() * (scale - 1.0f)));
        boss->upgradeDefense(static_cast<int>(boss->getDefense() * (scale - 1.0f) * 0.5f));
        boss->resetForNewBattle();
        return boss;
    }

    const int typeIdx = (wave - 1) % 4;
    const float scale = 1.0f + static_cast<float>(wave - 1) * 0.16f;
    auto scaleInt = [scale](int v) { return std::max(1, static_cast<int>(std::round(v * scale))); };

    switch (typeIdx) {
        case 0:
            return std::make_unique<Enemy>(
                "Thornback Golem", scaleInt(125), 70, 95, scaleInt(16), scaleInt(11), 0.08f,
                Element::Earth, "Seismic Crush", "golem", 45 + wave * 8, 25 + wave * 5);
        case 1:
            return std::make_unique<Enemy>(
                "Tempest Drake", scaleInt(132), 80, 105, scaleInt(19), scaleInt(9), 0.15f,
                Element::Lightning, "Storm Breath", "drake", 50 + wave * 8, 30 + wave * 5);
        case 2:
            return std::make_unique<Enemy>(
                "Cinder Executioner", scaleInt(142), 90, 100, scaleInt(21), scaleInt(10), 0.14f,
                Element::Fire, "Inferno Cleave", "demon", 55 + wave * 9, 35 + wave * 5);
        default:
            return std::make_unique<Enemy>(
                "Glacial Revenant", scaleInt(148), 95, 105, scaleInt(20), scaleInt(12), 0.14f,
                Element::Ice, "Frost Nova", "wraith", 60 + wave * 9, 38 + wave * 5);
    }
}

} // namespace el
