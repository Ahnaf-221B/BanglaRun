#pragma once
#include <string>

// Three original, fictional runners with a football flavor. They are NOT
// depictions of real athletes (no real names, photos, or voice clips are
// used anywhere in the project) — each has its own invented backstory,
// kit, and gameplay perk so picking a character actually matters.
struct CharacterSkin {
    std::string name;        // display name
    std::string club;        // fictional club
    std::string role;        // playstyle blurb
    std::string callout;     // original signature shout used for its celebration sfx
    int number;

    float jerseyR, jerseyG, jerseyB;
    float shortsR, shortsG, shortsB;
    float skinR, skinG, skinB;
    float hairR, hairG, hairB;

    float speedMul;   // base running speed multiplier
    float jumpMul;    // jump impulse multiplier
    float slideMul;   // slide duration multiplier
};

class CharacterRoster {
public:
    static int count();
    static const CharacterSkin& get(int index);
};
