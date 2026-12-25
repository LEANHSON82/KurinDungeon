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
    {"Strength in numbers", "Dice +1 for each other living enemy of its kind"},
    {"Swift", "Dice +2 against heroes slower than the skill it uses"},
    {"Rises again", "The first time it falls it stands up again with 30% HP. A last hit with Blunt stops that"},
    {"Healer", "Heals its weakest ally whenever one is hurt. Win a clash against that skill to stop it"},
    {"Hunter", "Its first skill always aims at the hero with the least HP"},
    {"Bulwark", "Gains 10 Block every turn. While it has Block, its allies take half damage"},
    {"Sniper", "Its attacks deal 50% more when nobody clashes with them"},
    {"Quick draw", "Its attacks have 1 more die when they are faster than the hero they aim at"},
    {"Long spell", "If it loses no clash this turn, its dice are +3 next turn"},
    {"Protector", "Gives 5 Block to every ally at the start of each turn"},
    {"Poisoned knives", "Its first skill always aims at the slowest hero. Every hit adds 1 Poison"},
    {"Brawler", "The first clash it wins each turn gives it 1 Strength"},
    {"Iron plates", "The first hit it takes each turn deals half damage"},
    {"Last gift", "Heals every ally 12 HP when it dies"},
    {"Vampire", "Every hit heals it by half the HP it takes"},
    {"Evil gaze", "Marks one hero each turn. The first skill of every enemy aims at that hero"},
    {"Piercing trident", "Its hits ignore Block"},
    {"Lash", "A hero it hits has 2 less speed next turn"},
    {"Skewer", "Its attacks also hit the hero next to the target for half damage"},
    {"Thief", "The first clash it wins each turn steals 1 energy"},
    {"Molten skin", "Heroes who hit it in melee gain 2 Burn, once per skill"},
    {"Fuse", "Explodes on your whole team when the count ends. Kill it or stop Gather Power first"},
    {"Kindler", "Deals 50% more damage to heroes with Burn"},
    {"Pack hunt", "After one Hellhound bites a hero, the others have dice +3 against that hero this turn"},
    {"Falls apart", "Every 20% HP it loses drops one Small Slime"},
    {"Orders", "Gives an order each turn: allies get dice +2, or 8 Block. If none of his hits land this turn, he gives no order next turn"},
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
    "Rises again!",
    "Slowed",
    "Scared",
    "-1 energy",
};

const TraitDefinition &GetTraitDefinition(EnemyTrait trait)
{
    return traits[static_cast<int>(trait)];
}

const char *GetNoteText(BattleNote note)
{
    return notes[static_cast<int>(note)];
}
