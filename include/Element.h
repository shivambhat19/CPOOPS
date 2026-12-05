#pragma once

#include <string>

namespace el {

enum class Element {
    Fire,
    Earth,
    Lightning,
    Ice,
    Dark
};

inline std::string elementToString(Element elem) {
    switch (elem) {
        case Element::Fire:      return "Fire";
        case Element::Earth:     return "Earth";
        case Element::Lightning: return "Lightning";
        case Element::Ice:       return "Ice";
        case Element::Dark:      return "Dark";
    }
    return "Dark";
}

inline bool hasElementalAdvantage(Element attacker, Element defender) {
    switch (attacker) {
        case Element::Fire:      return defender == Element::Earth;
        case Element::Earth:     return defender == Element::Lightning;
        case Element::Lightning: return defender == Element::Ice;
        case Element::Ice:       return defender == Element::Fire;
        case Element::Dark:      return false; // Dark has no elemental advantage
    }
    return false;
}

inline float getElementalMultiplier(Element attacker, Element defender) {
    return hasElementalAdvantage(attacker, defender) ? 1.35f : 1.0f;
}

} // namespace el
