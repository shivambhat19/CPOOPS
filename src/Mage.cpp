#include "Mage.h"
#include <algorithm>
#include <cmath>

namespace el {

Mage::Mage()
    : Character("Mage", 120, 120, 80, 30, 9, 0.18f, Element::Fire) {}

ActionResult Mage::performSpecialAbility(Character& target) {
    ActionResult res;
    res.actionType = ActionType::SpecialAbility;
    res.actorName = m_name;
    res.targetName = target.getName();
    res.actionName = getSpecialName();
    res.effectElement = m_element;

    if (m_specialCooldown > 0) {
        res.message = "Fire Blast is on cooldown!";
        return res;
    }
    if (!spendMana(getSpecialManaCost())) {
        res.message = "Not enough Mana!";
        return res;
    }

    triggerSpecialCooldown();

    bool crit = false;
    const int raw = calculateBaseDamage(1.90f, crit, 0.12f);

    bool outCrit = false;
    bool outElemAdv = false;
    bool outBlocked = false;
    const int dealt = target.receiveDamage(raw, m_element, outCrit, outElemAdv, outBlocked, crit, 0.15f);

    const int burnDmg = std::max(6, static_cast<int>(std::round(static_cast<float>(m_attack) * 0.30f)));
    target.applyBurn(burnDmg, 2);

    res.success = true;
    res.damageDealt = dealt;
    res.wasCritical = outCrit;
    res.elementalAdvantage = outElemAdv;
    res.wasBlocked = outBlocked;
    res.appliedBurn = true;
    res.message = outCrit ? "Critical Fire Blast! Enemy is Burned!" : "Fire Blast ignites the enemy!";
    return res;
}

std::unique_ptr<Character> Mage::clone() const {
    return std::make_unique<Mage>(*this);
}

} // namespace el
