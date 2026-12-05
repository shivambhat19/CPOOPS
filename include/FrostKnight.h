#pragma once

#include "Character.h"

namespace el {

class FrostKnight : public Character {
public:
    FrostKnight();
    ~FrostKnight() override = default;

    ActionResult performSpecialAbility(Character& target) override;
    std::string getRoleName() const override { return "Defense"; }
    std::string getSpecialName() const override { return "Ice Storm"; }
    std::string getSpecialDescription() const override {
        return "Unleashes a blizzard that freezes the enemy solid.";
    }
    int getSpecialManaCost() const override { return 35; }
    int getSpecialCooldownMax() const override { return 3; }
    std::string getSpriteKey() const override { return "frost_knight"; }
    std::unique_ptr<Character> clone() const override;
};

} // namespace el
