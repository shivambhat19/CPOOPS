#pragma once

#include "Character.h"

namespace el {

class Assassin : public Character {
public:
    Assassin();
    ~Assassin() override = default;

    ActionResult performSpecialAbility(Character& target) override;
    std::string getRoleName() const override { return "Damage"; }
    std::string getSpecialName() const override { return "Shadow Strike"; }
    std::string getSpecialDescription() const override {
        return "Pierces 60% armor with lethal critical-hit precision.";
    }
    int getSpecialManaCost() const override { return 30; }
    int getSpecialCooldownMax() const override { return 2; }
    std::string getSpriteKey() const override { return "assassin"; }
    std::unique_ptr<Character> clone() const override;
};

} // namespace el
