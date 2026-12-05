#include "Boss.h"
#include <algorithm>
#include <cmath>

namespace el {

Boss::Boss()
    : Enemy("Malakor, Abyssal Overlord",
            280,
            140,
            130,
            29,
            16,
            0.16f,
            Element::Dark,
            "Abyssal Annihilation",
            "boss",
            300,
            200) {}

int Boss::getPhase() const {
    const float ratio = static_cast<float>(m_hp) / static_cast<float>(std::max(1, m_maxHp));
    if (ratio <= 0.25f) return 3;
    if (ratio <= 0.60f) return 2;
    return 1;
}

std::string Boss::getPhaseName() const {
    switch (getPhase()) {
        case 1: return "Phase I: Sovereign";
        case 2: return "Phase II: Void Awakening";
        case 3: return "Phase III: Abyssal Fury";
    }
    return "Phase I";
}

bool Boss::updatePhaseTransition(std::string& outAnnouncement) {
    const int current = getPhase();
    if (current > m_lastAnnouncedPhase) {
        m_lastAnnouncedPhase = current;
        if (current == 2) {
            restoreMana(35);
            restoreStamina(30);
            outAnnouncement = "PHASE 2: Void Awakening! Malakor's power surges!";
        } else if (current == 3) {
            restoreMana(50);
            restoreStamina(50);
            outAnnouncement = "PHASE 3: Abyssal Fury! Malakor unleashes full wrath!";
        }
        return true;
    }
    return false;
}

float Boss::getPhaseDamageMultiplier() const {
    switch (getPhase()) {
        case 2: return 1.20f;
        case 3: return 1.42f;
        default: return 1.0f;
    }
}

ActionType Boss::decideAction(const BattleContext& ctx) const {
    const int phase = getPhase();
    const float roll = randomUnit();

    if (phase == 1) {
        // Phase 1: Primarily normal attacks with occasional guard/heavy counter
        if (ctx.consecutivePlayerDefends >= 2 && canUseHeavyAttack() && roll < 0.65f) {
            return ActionType::HeavyAttack;
        }
        if (canUseSpecial() && roll < 0.18f) {
            return ActionType::SpecialAbility;
        }
        return ActionType::NormalAttack;
    }

    if (phase == 2) {
        // Phase 2 (<60% HP): Stronger attacks & frequent specials
        if (canUseSpecial() && roll < 0.45f) {
            return ActionType::SpecialAbility;
        }
        if (canUseHeavyAttack() && roll < 0.80f) {
            return ActionType::HeavyAttack;
        }
        return ActionType::NormalAttack;
    }

    // Phase 3 (<25% HP): Aggressive all-out assault
    if (canUseSpecial() && roll < 0.60f) {
        return ActionType::SpecialAbility;
    }
    if (canUseHeavyAttack() && roll < 0.92f) {
        return ActionType::HeavyAttack;
    }
    return ActionType::NormalAttack;
}

ActionResult Boss::performNormalAttack(Character& target) {
    ActionResult res = Enemy::performNormalAttack(target);
    if (res.success && getPhase() > 1) {
        const int bonus = static_cast<int>(std::round(static_cast<float>(res.damageDealt) * (getPhaseDamageMultiplier() - 1.0f)));
        if (bonus > 0 && target.isAlive()) {
            bool c = false, e = false, b = false;
            const int extra = target.receiveDamage(bonus, m_element, c, e, b, false, 0.15f);
            res.damageDealt += extra;
        }
    }
    return res;
}

ActionResult Boss::performHeavyAttack(Character& target) {
    ActionResult res;
    res.actionType = ActionType::HeavyAttack;
    res.actorName = m_name;
    res.targetName = target.getName();
    res.actionName = "Oblivion Cleave";
    res.effectElement = m_element;

    if (m_heavyCooldown > 0 || !spendStamina(HEAVY_STAMINA_COST)) {
        return performNormalAttack(target);
    }
    m_heavyCooldown = HEAVY_COOLDOWN_MAX + 1;

    const int phase = getPhase();
    const float mult = 1.55f * getPhaseDamageMultiplier();
    const float bonusCrit = (phase == 3) ? 0.15f : 0.05f;

    bool crit = false;
    const int raw = calculateBaseDamage(mult, crit, bonusCrit);
    bool outCrit = false, outElemAdv = false, outBlocked = false;
    const int dealt = target.receiveDamage(raw, m_element, outCrit, outElemAdv, outBlocked, crit, 0.20f);

    res.success = true;
    res.damageDealt = dealt;
    res.wasCritical = outCrit;
    res.elementalAdvantage = outElemAdv;
    res.wasBlocked = outBlocked;
    res.message = outBlocked
        ? "You blocked Oblivion Cleave!"
        : (phase == 3 ? "Malakor strikes with Abyssal Fury!" : "Malakor crushes with Oblivion Cleave!");
    return res;
}

ActionResult Boss::performSpecialAbility(Character& target) {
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

    const int phase = getPhase();
    const float mult = 1.75f * getPhaseDamageMultiplier();
    const float bonusCrit = (phase == 3) ? 0.20f : 0.08f;

    bool crit = false;
    const int raw = calculateBaseDamage(mult, crit, bonusCrit);
    bool outCrit = false, outElemAdv = false, outBlocked = false;
    const int dealt = target.receiveDamage(raw, m_element, outCrit, outElemAdv, outBlocked, crit, 0.28f);

    res.success = true;
    res.damageDealt = dealt;
    res.wasCritical = outCrit;
    res.elementalAdvantage = outElemAdv;
    res.wasBlocked = outBlocked;
    res.message = outBlocked
        ? "You weathered Abyssal Annihilation!"
        : "Malakor casts Abyssal Annihilation!";
    return res;
}

std::unique_ptr<Character> Boss::clone() const {
    return std::make_unique<Boss>(*this);
}

} // namespace el
