#include "Character.h"
#include <array>

namespace {
    const std::array<CharacterSkin, 3> kRoster = {{
        // Name        Club            Role                             Callout          #   jersey            shorts            skin              hair              speed jump slide
        { "Ibrahim Abdullah",   "Noakhali 11",     "Speedster - electric pace",    "LET'S GO!",     10, 1.0f,0.45f,0.15f,  0.10f,0.10f,0.10f, 0.85f,0.62f,0.48f, 0.15f,0.09f,0.06f, 1.10f,1.00f,0.95f },
        { "Mostafa Hossain",   "Barishal 21","Powerhouse - big aerial jumps","VAMOS!",         9, 0.15f,0.65f,0.30f, 0.95f,0.95f,0.95f, 0.92f,0.75f,0.60f, 0.05f,0.05f,0.05f, 0.97f,1.18f,1.00f },
        { "Junaid Mahmud","Sandwip 11",   "Technician - long slide window","ANDALE!",       7, 0.18f,0.32f,0.85f, 1.00f,0.85f,0.10f, 0.80f,0.55f,0.42f, 0.20f,0.13f,0.08f, 1.00f,1.00f,1.30f },
    }};
}

int CharacterRoster::count() { return (int)kRoster.size(); }

const CharacterSkin& CharacterRoster::get(int index) {
    if (index < 0) index = 0;
    if (index >= (int)kRoster.size()) index = (int)kRoster.size() - 1;
    return kRoster[index];
}
