#include "Assassin.h"

namespace el {

Assassin::Assassin()
    : Character("Assassin", 125, 85, 120, 28, 10, 0.30f, Element::Dark) {}

ActionResult Assassin::performSpecialAbility(Character& target) {
    ActionResult res;
    res.actionType = ActionType::SpecialAbility;
    res.actorName = m_name;
    res.targetName = target.getName();
    res.actionName = getSpecialName();
    res.effectElement = m_element;

    if (m_specialCooldown > 0) {
        res.message = "Shadow Strike is on cooldown!";
        return res;
    }
    if (!spendMana(getSpecialManaCost())) {
        res.message = "Not enough Mana!";
        return res;
    }

    triggerSpecialCooldown();

    bool crit = false;
    const int raw = calculateBaseDamage(1.75f, crit, 0.35f);

    bool outCrit = false;
    bool outElemAdv = false;
    bool outBlocked = false;
    const int dealt = target.receiveDamage(raw, m_element, outCrit, outElemAdv, outBlocked, crit, 0.60f);

    res.success = true;
    res.damageDealt = dealt;
    res.wasCritical = outCrit;
    res.elementalAdvantage = outElemAdv;
    res.wasBlocked = outBlocked;
    res.message = outCrit ? "Critical Shadow Strike!" : "Shadow Strike pierces enemy armor!";
    return res;
}

std::unique_ptr<Character> Assassin::clone() const {
    return std::make_unique<Assassin>(*this);
}

} // namespace el
