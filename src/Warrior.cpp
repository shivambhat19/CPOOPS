#include "Warrior.h"
#include <cmath>

namespace el {

Warrior::Warrior()
    : Character("Warrior", 165, 70, 110, 22, 18, 0.12f, Element::Earth) {}

ActionResult Warrior::performSpecialAbility(Character& target) {
    ActionResult res;
    res.actionType = ActionType::SpecialAbility;
    res.actorName = m_name;
    res.targetName = target.getName();
    res.actionName = getSpecialName();
    res.effectElement = m_element;

    if (m_specialCooldown > 0) {
        res.message = "Shield Bash is on cooldown!";
        return res;
    }
    if (!spendMana(getSpecialManaCost())) {
        res.message = "Not enough Mana!";
        return res;
    }

    triggerSpecialCooldown();

    bool crit = false;
    const int baseRaw = calculateBaseDamage(1.15f, crit);
    const int shieldBonus = static_cast<int>(std::round(static_cast<float>(m_defense) * 0.90f));
    const int totalRaw = baseRaw + shieldBonus;

    bool outCrit = false;
    bool outElemAdv = false;
    bool outBlocked = false;
    const int dealt = target.receiveDamage(totalRaw, m_element, outCrit, outElemAdv, outBlocked, crit, 0.10f);

    applyFortify(0.35f, 2);
    target.applyStunned(1);

    res.success = true;
    res.damageDealt = dealt;
    res.wasCritical = outCrit;
    res.elementalAdvantage = outElemAdv;
    res.wasBlocked = outBlocked;
    res.appliedStun = true;
    res.message = "Shield Bash! Enemy is Stunned!";
    return res;
}

std::unique_ptr<Character> Warrior::clone() const {
    return std::make_unique<Warrior>(*this);
}

} // namespace el
