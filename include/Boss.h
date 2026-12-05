#pragma once

#include "Enemy.h"

namespace el {

/**
 * Three-phase Final Boss demonstrating multi-level inheritance and virtual overrides.
 * Phase 1 (>60% HP): Normal & balanced tactical attacks.
 * Phase 2 (<=60% HP): Stronger void attacks & frequent Void Nova.
 * Phase 3 (<=25% HP): Relentless Abyssal Fury with high critical aggression.
 */
class Boss : public Enemy {
public:
    Boss();
    ~Boss() override = default;

    int getPhase() const;
    std::string getPhaseName() const;
    bool updatePhaseTransition(std::string& outAnnouncement);

    ActionType decideAction(const BattleContext& ctx) const override;
    ActionResult performNormalAttack(Character& target) override;
    ActionResult performHeavyAttack(Character& target) override;
    ActionResult performSpecialAbility(Character& target) override;
    std::string getRoleName() const override { return "Final Boss"; }
    std::unique_ptr<Character> clone() const override;

private:
    float getPhaseDamageMultiplier() const;
    int m_lastAnnouncedPhase = 1;
};

} // namespace el
