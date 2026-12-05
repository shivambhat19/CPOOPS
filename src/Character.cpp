#include "Character.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace el {

namespace {
std::mt19937& getRng() {
    static std::mt19937 rng{std::random_device{}()};
    return rng;
}
} // namespace

Character::Character(std::string name,
                     int maxHp,
                     int maxMana,
                     int maxStamina,
                     int attack,
                     int defense,
                     float critChance,
                     Element element)
    : m_name(std::move(name))
    , m_hp(std::max(1, maxHp))
    , m_maxHp(std::max(1, maxHp))
    , m_mana(std::max(0, maxMana))
    , m_maxMana(std::max(0, maxMana))
    , m_stamina(std::max(0, maxStamina))
    , m_maxStamina(std::max(0, maxStamina))
    , m_attack(std::max(1, attack))
    , m_defense(std::max(0, defense))
    , m_critChance(std::clamp(critChance, 0.0f, 0.95f))
    , m_element(element) {}

float Character::randomUnit() {
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    return dist(getRng());
}

int Character::calculateBaseDamage(float multiplier, bool& outCritical, float bonusCritChance) const {
    const float variance = 0.92f + randomUnit() * 0.16f;
    float raw = static_cast<float>(m_attack) * multiplier * variance;

    const float totalCrit = std::clamp(m_critChance + bonusCritChance, 0.0f, 0.95f);
    outCritical = randomUnit() < totalCrit;
    if (outCritical) {
        raw *= 1.65f;
    }

    return std::max(1, static_cast<int>(std::round(raw)));
}

int Character::receiveDamage(int rawDamage,
                             Element attackerElement,
                             bool& outCritical,
                             bool& outElementalAdvantage,
                             bool& outWasBlocked,
                             bool isCritical,
                             float defensePenetration) {
    outCritical = isCritical;
    outElementalAdvantage = hasElementalAdvantage(attackerElement, m_element);
    outWasBlocked = m_isDefending;

    const float elemMult = outElementalAdvantage ? 1.35f : 1.0f;
    const float effectiveDef = static_cast<float>(m_defense) * (1.0f - std::clamp(defensePenetration, 0.0f, 1.0f));

    // Smooth mitigation curve so defense stays meaningful at all levels without zeroing hits
    const float mitigation = 100.0f / (100.0f + effectiveDef * 2.2f);
    float finalDmg = static_cast<float>(std::max(1, rawDamage)) * elemMult * mitigation;

    if (m_isDefending) {
        finalDmg *= 0.45f;
        m_isDefending = false;
    }
    if (m_fortifyTurns > 0) {
        finalDmg *= (1.0f - std::clamp(m_fortifyBonus, 0.0f, 0.75f));
    }

    const int applied = std::max(1, static_cast<int>(std::round(finalDmg)));
    m_hp = std::max(0, m_hp - applied);
    return applied;
}

ActionResult Character::performNormalAttack(Character& target) {
    ActionResult res;
    res.actionType = ActionType::NormalAttack;
    res.actorName = m_name;
    res.targetName = target.getName();
    res.actionName = "Attack";
    res.effectElement = m_element;

    bool crit = false;
    const int raw = calculateBaseDamage(1.0f, crit);

    bool outCrit = false;
    bool outElemAdv = false;
    bool outBlocked = false;
    const int dealt = target.receiveDamage(raw, m_element, outCrit, outElemAdv, outBlocked, crit, 0.0f);

    // Normal attacks recover a small amount of stamina and mana to prevent resource lock
    restoreStamina(12);
    restoreMana(6);

    res.success = true;
    res.damageDealt = dealt;
    res.wasCritical = outCrit;
    res.elementalAdvantage = outElemAdv;
    res.wasBlocked = outBlocked;

    if (outBlocked) {
        res.message = target.getName() + " blocked part of the attack!";
    } else if (outCrit) {
        res.message = "Critical Hit!";
    } else {
        res.message = m_name + " strikes " + target.getName() + "!";
    }
    return res;
}

ActionResult Character::performHeavyAttack(Character& target) {
    ActionResult res;
    res.actionType = ActionType::HeavyAttack;
    res.actorName = m_name;
    res.targetName = target.getName();
    res.actionName = "Heavy Attack";
    res.effectElement = m_element;

    if (m_heavyCooldown > 0) {
        res.message = "Heavy Attack on cooldown!";
        return res;
    }
    if (!spendStamina(HEAVY_STAMINA_COST)) {
        res.message = "Not enough Stamina!";
        return res;
    }

    m_heavyCooldown = HEAVY_COOLDOWN_MAX + 1;

    bool crit = false;
    const int raw = calculateBaseDamage(1.55f, crit, 0.05f);

    bool outCrit = false;
    bool outElemAdv = false;
    bool outBlocked = false;
    const int dealt = target.receiveDamage(raw, m_element, outCrit, outElemAdv, outBlocked, crit, 0.10f);

    res.success = true;
    res.damageDealt = dealt;
    res.wasCritical = outCrit;
    res.elementalAdvantage = outElemAdv;
    res.wasBlocked = outBlocked;

    if (outBlocked) {
        res.message = target.getName() + " braced against the heavy blow!";
    } else if (outCrit) {
        res.message = "Crushing Critical Hit!";
    } else {
        res.message = m_name + " lands a Heavy Attack!";
    }
    return res;
}

ActionResult Character::defend() {
    ActionResult res;
    res.success = true;
    res.actionType = ActionType::Defend;
    res.actorName = m_name;
    res.targetName = m_name;
    res.actionName = "Defend";
    res.effectElement = m_element;

    m_isDefending = true;
    restoreStamina(22);
    restoreMana(15);

    res.message = m_name + " raises guard and recovers energy!";
    return res;
}

void Character::heal(int amount) {
    if (amount <= 0) {
        return;
    }
    m_hp = std::min(m_maxHp, m_hp + amount);
}

void Character::restoreMana(int amount) {
    if (amount <= 0) {
        return;
    }
    m_mana = std::min(m_maxMana, m_mana + amount);
}

void Character::restoreStamina(int amount) {
    if (amount <= 0) {
        return;
    }
    m_stamina = std::min(m_maxStamina, m_stamina + amount);
}

bool Character::spendMana(int amount) {
    if (amount < 0 || m_mana < amount) {
        return false;
    }
    m_mana -= amount;
    return true;
}

bool Character::spendStamina(int amount) {
    if (amount < 0 || m_stamina < amount) {
        return false;
    }
    m_stamina -= amount;
    return true;
}

void Character::resetForNewBattle() {
    m_hp = m_maxHp;
    m_mana = m_maxMana;
    m_stamina = m_maxStamina;
    m_isDefending = false;
    m_fortifyBonus = 0.0f;
    m_fortifyTurns = 0;
    m_specialCooldown = 0;
    m_heavyCooldown = 0;
    clearCrowdControl();
}

void Character::beginTurn() {
    m_isDefending = false;
}

void Character::endTurn() {
    if (m_specialCooldown > 0) {
        --m_specialCooldown;
    }
    if (m_heavyCooldown > 0) {
        --m_heavyCooldown;
    }
    if (m_fortifyTurns > 0) {
        --m_fortifyTurns;
        if (m_fortifyTurns == 0) {
            m_fortifyBonus = 0.0f;
        }
    }
}

ActionResult Character::processBurnTick() {
    ActionResult res;
    res.actorName = "Burn";
    res.targetName = m_name;
    res.effectElement = Element::Fire;

    if (m_burnTurns <= 0 || !isAlive()) {
        return res;
    }

    --m_burnTurns;
    const int dmg = std::max(1, m_burnDamage);
    m_hp = std::max(0, m_hp - dmg);
    res.success = true;
    res.damageDealt = dmg;
    res.appliedBurn = true;
    res.message = m_name + " suffers " + std::to_string(dmg) + " burn damage!";

    if (m_burnTurns == 0) {
        m_burnDamage = 0;
    }
    return res;
}

void Character::applyLevelUpBonuses(int newLevel) {
    m_level = std::max(1, newLevel);
    m_maxHp += 18;
    m_maxMana += 10;
    m_maxStamina += 10;
    m_attack += 4;
    m_defense += 2;
    m_critChance = std::min(0.60f, m_critChance + 0.01f);

    m_hp = m_maxHp;
    m_mana = m_maxMana;
    m_stamina = m_maxStamina;
}

void Character::upgradeAttack(int delta) {
    m_attack = std::max(1, m_attack + delta);
}

void Character::upgradeDefense(int delta) {
    m_defense = std::max(0, m_defense + delta);
}

void Character::upgradeMaxHp(int delta) {
    m_maxHp = std::max(10, m_maxHp + delta);
    m_hp = std::min(m_maxHp, m_hp + std::max(0, delta));
}

void Character::setHpForWaveCarryover(int hp) {
    m_hp = std::clamp(hp, 1, m_maxHp);
}

void Character::setDefending(bool defending) {
    m_isDefending = defending;
}

void Character::applyFortify(float reductionBonus, int turns) {
    m_fortifyBonus = std::clamp(reductionBonus, 0.0f, 0.75f);
    m_fortifyTurns = std::max(0, turns);
}

void Character::applyFrozen(int turns) {
    m_frozenTurns = std::max(m_frozenTurns, turns);
}

void Character::applyStunned(int turns) {
    m_stunnedTurns = std::max(m_stunnedTurns, turns);
}

void Character::applyBurn(int damagePerTurn, int turns) {
    m_burnDamage = std::max(m_burnDamage, damagePerTurn);
    m_burnTurns = std::max(m_burnTurns, turns);
}

bool Character::consumeControlSkip(std::string& outMessage, bool& outWasFrozen, bool& outWasStunned) {
    outWasFrozen = false;
    outWasStunned = false;
    if (m_frozenTurns > 0) {
        --m_frozenTurns;
        outWasFrozen = true;
        outMessage = "Enemy is Frozen!";
        return true;
    }
    if (m_stunnedTurns > 0) {
        --m_stunnedTurns;
        outWasStunned = true;
        outMessage = m_name + " is Stunned and cannot attack!";
        return true;
    }
    return false;
}

void Character::clearCrowdControl() {
    m_frozenTurns = 0;
    m_stunnedTurns = 0;
    m_burnTurns = 0;
    m_burnDamage = 0;
}

bool Character::canUseHeavyAttack() const {
    return m_heavyCooldown == 0 && m_stamina >= HEAVY_STAMINA_COST;
}

bool Character::canUseSpecial() const {
    return m_specialCooldown == 0 && m_mana >= getSpecialManaCost();
}

void Character::triggerSpecialCooldown() {
    m_specialCooldown = getSpecialCooldownMax() + 1;
}

} // namespace el
