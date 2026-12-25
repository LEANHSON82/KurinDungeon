#pragma once
#include <map>
#include <string>
#include "cards/card.h"
#include "characters/character.h"
#include "characters/talk.h"
#include "combat/enemies/enemyDefinition.h"
#include "combat/shots/shot.h"
#include "events/event.h"
#include "map/theme.h"
#include "relics/relic.h"

extern const std::map<std::string, CardId> cardIdNames;
extern const std::map<std::string, CardOwner> cardOwnerNames;
extern const std::map<std::string, TechniqueId> techniqueIdNames;
extern const std::map<std::string, CardKind> cardKindNames;
extern const std::map<std::string, HitType> hitTypeNames;
extern const std::map<std::string, Heart> heartNames;
extern const std::map<std::string, Target> targetNames;
extern const std::map<std::string, AreaStyle> areaStyleNames;
extern const std::map<std::string, StrikeStyle> strikeStyleNames;
extern const std::map<std::string, EffectType> effectTypeNames;
extern const std::map<std::string, StatusType> statusNames;
extern const std::map<std::string, EnemyId> enemyIdNames;
extern const std::map<std::string, IntentType> intentTypeNames;
extern const std::map<std::string, EnemyTrait> enemyTraitNames;
extern const std::map<std::string, Twist> twistNames;
extern const std::map<std::string, ShotId> shotIdNames;
extern const std::map<std::string, ShotPath> shotPathNames;
extern const std::map<std::string, RelicId> relicIdNames;
extern const std::map<std::string, RelicTrigger> relicTriggerNames;
extern const std::map<std::string, EventId> eventIdNames;
extern const std::map<std::string, OutcomeType> outcomeTypeNames;
extern const std::map<std::string, NpcId> npcIdNames;
extern const std::map<std::string, Mood> moodNames;
extern const std::map<std::string, CharacterId> characterIdNames;
extern const std::map<std::string, Keyword> keywordNames;
extern const std::map<std::string, ThemeId> themeIdNames;
