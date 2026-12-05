#include "FrostKnight.h"

namespace el {

FrostKnight::FrostKnight()
    : Character("Frost Knight", 150, 95, 100, 24, 16, 0.15f, Element::Ice) {}

ActionResult FrostKnight::performSpecialAbility(Character& target) {
    ActionResult res;
    res.actionType = ActionType::SpecialAbility;
    res.actorName = m_name;
    res.targetName = target.getName();
    res.actionName = getSpecialName();
    res.effectElement = m_element;

    if (m_specialCooldown > 0) {
        res.message = "Ice Storm is on cooldown!";
        return res;
    }
    if (!spendMana(getSpecialManaCost())) {
        res.message = "Not enough Mana!";
        return res;
    }

    triggerSpecialCooldown();

    bool crit = false;
    const int raw = calculateBaseDamage(1.45f, crit);

    bool outCrit = false;
    bool outElemAdv = false;
    bool outBlocked = false;
    const int dealt = target.receiveDamage(raw, m_element, outCrit, outElemAdv, outBlocked, crit, 0.15f);

    target.applyFrozen(1);

    res.success = true;
    res.damageDealt = dealt;
    res.wasCritical = outCrit;
    res.elementalAdvantage = outElemAdv;
    res.wasBlocked = outBlocked;
    res.appliedFreeze = true;
    res.message = "Enemy is Frozen!";
    return res;
}

std::unique_ptr<Character> FrostKnight::clone() const {
    return std::make_unique<FrostKnight>(*this);
}

} // namespace el
