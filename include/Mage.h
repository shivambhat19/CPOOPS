#pragma once

#include "Character.h"

namespace el {

class Mage : public Character {
public:
    Mage();
    ~Mage() override = default;

    ActionResult performSpecialAbility(Character& target) override;
    std::string getRoleName() const override { return "Magic"; }
    std::string getSpecialName() const override { return "Fire Blast"; }
    std::string getSpecialDescription() const override {
        return "High-damage arcane inferno that burns foes over time.";
    }
    int getSpecialManaCost() const override { return 35; }
    int getSpecialCooldownMax() const override { return 2; }
    std::string getSpriteKey() const override { return "mage"; }
    std::unique_ptr<Character> clone() const override;
};

} // namespace el
