#include "enemyTrait.h"

static const TraitDefinition traits[traitCount]{
    {"", ""},
    {"Graves", "Fallen enemies leave a grave, and each grave can rise again as a Skeleton. A last hit with Blunt leaves no grave"},
    {"Two stances", "Changes stance every 2 turns. Pounce: fast, many dice. Bear: slow, heavy dice and Block"},
    {"Challenge", "Challenges one hero each turn. That hero wins a clash: it loses 2 Strength. That hero does not clash with it: it gains 1 Strength"},
    {"Burning floor", "Every 3rd turn your whole team gains 4 Burn, unless 3 of your skills win a clash that turn"},
    {"Headsman", "Dice +4 against heroes at half HP or less"},
    {"Lance", "Very fast, and every hit ignores Block"},
    {"Momentum", "Gains 1 Momentum each turn it loses no clash: dice +1 for each. Losing one clash takes it all away"},
    {"Greatsword", "Slow, but it wins the clash when the dice are equal"},
    {"Frenzy", "Gains 1 Strength every turn"},
    {"Hot core", "Every hit it takes heats the core by 1, but a hit of the heart it fears cools it by 1. At 5 it burns your whole team"},
    {"Followers", "Takes half damage while another enemy is alive"},
    {"Charm", "Its hits also take 1 Morale from the hero"},
    {"Armour breaker", "Its hits destroy the Block of your whole team"},
};

static const char *const notes[noteCount]{
    "+1 grave",
    "Pounce stance",
    "Bear stance",
    "Stronger",
    "Weaker",
    "The floor burns!",
    "The floor cools",
    "The core erupts!",
    "Charmed",
    "Special skill locked",
    "Block broken",
    "Special next turn!",
    "Special stopped!",
};

const TraitDefinition &GetTraitDefinition(EnemyTrait trait)
{
    return traits[static_cast<int>(trait)];
}

const char *GetNoteText(BattleNote note)
{
    return notes[static_cast<int>(note)];
}
