#pragma once

#include "Character.h"

namespace el {

class Warrior : public Character {
public:
    Warrior();
    ~Warrior() override = default;

    ActionResult performSpecialAbility(Character& target) override;
    std::string getRoleName() const override { return "Tank"; }
    std::string getSpecialName() const override { return "Shield Bash"; }
    std::string getSpecialDescription() const override {
        return "Stuns enemy & fortifies defense with seismic impact.";
    }
    int getSpecialManaCost() const override { return 30; }
    int getSpecialCooldownMax() const override { return 3; }
    std::string getSpriteKey() const override { return "warrior"; }
    std::unique_ptr<Character> clone() const override;
};

} // namespace el
