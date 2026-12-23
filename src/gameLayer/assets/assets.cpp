#include <algorithm>
#include "assets.h"
#include "toneImage.h"
#include "cards/cardDatabase.h"
#include "characters/characterDatabase.h"
#include "combat/enemies/enemyDatabase.h"
#include "combat/shots/shotDatabase.h"
#include "data/enumNames.h"
#include "relics/relicDatabase.h"

const float horizonDrop = 360.0f;
const float shoreDrop = 42.0f;
const float heroScale = 5.0f;
const float usualHeight = 100.0f;

const char *ResourcePath(const char *file)
{
    return TextFormat("%sresources/%s", GetApplicationDirectory(), file);
}

static Texture2D LoadGameTexture(Assets &assets, const char *file)
{
    Texture2D texture = LoadTexture(ResourcePath(file));
    SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    assets.textures.push_back(texture);
    return texture;
}

static Texture2D LoadTonedTexture(Assets &assets, const char *file, SkillTone tone)
{
    Image image = LoadImage(ResourcePath(file));
    PaintInTone(image, tone);
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    assets.textures.push_back(texture);
    return texture;
}

static BoxImage LoadBox(Assets &assets, const char *file, Rectangle part, float cornerX, float cornerY, float scale = 6.0f)
{
    BoxImage box;
    box.texture = LoadGameTexture(assets, file);
    box.part = part;
    box.cornerX = cornerX;
    box.cornerY = cornerY;
    box.scale = scale;
    return box;
}

static Scene LoadScene(Assets &assets, const char *name, float drop = 0.0f)
{
    Scene scene;
    scene.drop = drop;
    scene.backdrop = LoadGameTexture(assets, TextFormat("images/backgrounds/%s_back.png", name));
    scene.ground = LoadGameTexture(assets, TextFormat("images/backgrounds/%s_ground.png", name));
    return scene;
}

static SpriteSheet LoadSheet(Assets &assets, const char *character, const char *animation)
{
    SpriteSheet sheet;
    sheet.texture = LoadGameTexture(assets, TextFormat("images/characters/%s/%s.png", character, animation));
    sheet.shadow = LoadGameTexture(assets, TextFormat("images/characters/%s/shadow_only/%s.png", character, animation));
    sheet.frameCount = sheet.texture.height > 0 ? sheet.texture.width / sheet.texture.height : 0;
    return sheet;
}

static CharacterSprites LoadCharacter(Assets &assets, const char *character, const std::string &idle = "idle", const std::vector<std::string> &attacks = {"attack01"})
{
    CharacterSprites sprites;
    sprites.idle = LoadSheet(assets, character, idle.c_str());
    for (const std::string &attack : attacks)
    {
        sprites.attacks.push_back(LoadSheet(assets, character, attack.c_str()));
    }
    if (FileExists(ResourcePath(TextFormat("images/characters/%s/walk.png", character))))
    {
        sprites.walk = LoadSheet(assets, character, "walk");
    }
    sprites.hurt = LoadSheet(assets, character, "hurt");
    sprites.death = LoadSheet(assets, character, "death");
    return sprites;
}

static float MeasureHeadLift(const EnemyDefinition &enemy, float scale)
{
    Image image = LoadImage(ResourcePath(TextFormat("images/characters/%s/%s.png", enemy.folder.c_str(), enemy.idle.c_str())));
    float frameSize = static_cast<float>(image.height);
    ImageCrop(&image, {0.0f, 0.0f, frameSize, frameSize});
    float headY = GetImageAlphaBorder(image, 0.0f).y;
    UnloadImage(image);
    return std::max(0.0f, (frameSize * feetPart - headY) * scale - usualHeight);
}

static void LoadSkills(Assets &assets, const std::string &name, EnemyId id)
{
    const EnemyDefinition &enemy = GetEnemyDefinition(id);
    std::vector<Intent> moves = enemy.moves;
    moves.insert(moves.end(), enemy.rageMoves.begin(), enemy.rageMoves.end());
    moves.insert(moves.end(), enemy.aloneMoves.begin(), enemy.aloneMoves.end());
    moves.push_back(enemy.helpMove);
    for (std::size_t i = 0; i < moves.size(); i++)
    {
        const char *file = TextFormat("images/skills/%s_%d.png", name.c_str(), static_cast<int>(i));
        if (!FileExists(ResourcePath(file)))
        {
            return;
        }
        assets.skills[static_cast<int>(id)].push_back(LoadGameTexture(assets, file));
    }
}

static CharacterSprites LoadEnemy(Assets &assets, const EnemyDefinition &enemy)
{
    CharacterSprites sprites = LoadCharacter(assets, enemy.folder.c_str(), enemy.idle, enemy.attacks);
    sprites.headLift = MeasureHeadLift(enemy, sprites.idle.scale - 1.0f);
    if (enemy.canBlock)
    {
        sprites.block = LoadSheet(assets, enemy.folder.c_str(), "block");
    }
    if (!enemy.appear.empty())
    {
        sprites.appear = LoadSheet(assets, enemy.folder.c_str(), enemy.appear.c_str());
    }
    return sprites;
}

static SpriteSheet LoadShotSheet(Assets &assets, const Shot &shot)
{
    SpriteSheet sheet;
    sheet.texture = LoadGameTexture(assets, shot.picture.c_str());
    sheet.frameCount = sheet.texture.height > 0 ? sheet.texture.width / sheet.texture.height : 0;
    return sheet;
}

static CharacterSprites MakeHeroSize(CharacterSprites sprites)
{
    sprites.idle.scale = heroScale;
    sprites.walk.scale = heroScale;
    for (SpriteSheet &attack : sprites.attacks)
    {
        attack.scale = heroScale;
    }
    sprites.block.scale = heroScale;
    sprites.hurt.scale = heroScale;
    sprites.death.scale = heroScale;
    return sprites;
}

static std::string GetFaceName(const std::string &folder)
{
    return folder.substr(folder.find('_') + 1);
}

static CharacterSprites LoadHero(Assets &assets, const std::string &folder)
{
    CharacterSprites sprites = LoadCharacter(assets, folder.c_str());
    if (FileExists(ResourcePath(TextFormat("images/characters/%s/block.png", folder.c_str()))))
    {
        sprites.block = LoadSheet(assets, folder.c_str(), "block");
    }
    return MakeHeroSize(sprites);
}

static std::vector<int> GetFontCodepoints()
{
    const int extraLetters[] = {0x102, 0x103, 0x110, 0x111, 0x128, 0x129, 0x168, 0x169, 0x1A0, 0x1A1, 0x1AF, 0x1B0};
    std::vector<int> codepoints;
    for (int code = 0x20; code <= 0x7E; code++)
    {
        codepoints.push_back(code);
    }
    for (int code = 0xC0; code <= 0xFF; code++)
    {
        codepoints.push_back(code);
    }
    for (int code : extraLetters)
    {
        codepoints.push_back(code);
    }
    for (int code = 0x1EA0; code <= 0x1EF9; code++)
    {
        codepoints.push_back(code);
    }
    return codepoints;
}

static Font LoadGameFont(const char *file, int size)
{
    if (!FileExists(ResourcePath(file)))
    {
        return GetFontDefault();
    }
    std::vector<int> codepoints = GetFontCodepoints();
    Font font = LoadFontEx(ResourcePath(file), size, codepoints.data(), static_cast<int>(codepoints.size()));
    SetTextureFilter(font.texture, TEXTURE_FILTER_POINT);
    return font;
}

static void UnloadGameFont(Font &font)
{
    if (font.texture.id != GetFontDefault().texture.id)
    {
        UnloadFont(font);
    }
}

void LoadAssets(Assets &assets)
{
    assets.font = LoadGameFont("fonts/kurin_pixel.ttf", mainFontSize);
    assets.titleFont = LoadGameFont("fonts/kurin_pixel.ttf", titleFontSize);
    assets.logo = LoadGameTexture(assets, "images/branding/kurin-logo.png");
    assets.splash = LoadGameTexture(assets, "images/branding/kurin-splash.png");

    assets.forest = LoadScene(assets, "forest");
    assets.autumnForest = LoadScene(assets, "autumn_forest", horizonDrop);
    assets.duskField = LoadScene(assets, "dusk_field", horizonDrop);
    assets.desert = LoadScene(assets, "desert");
    assets.cave = LoadScene(assets, "cave", horizonDrop);
    assets.lagoon = LoadScene(assets, "lagoon");
    assets.hell = LoadScene(assets, "hell");
    assets.lagoon.propDrop = shoreDrop;
    assets.menuSky = LoadGameTexture(assets, "images/backgrounds/menu_sky.png");
    assets.menuCastle = LoadGameTexture(assets, "images/backgrounds/menu_castle.png");
    assets.menuCloud = LoadGameTexture(assets, "images/backgrounds/menu_cloud.png");
    assets.menuGround = LoadGameTexture(assets, "images/backgrounds/menu_ground.png");

    for (int i = 0; i < characterCount; i++)
    {
        const CharacterDefinition &hero = GetCharacter(static_cast<CharacterId>(i));
        assets.heroes[i] = LoadHero(assets, hero.folder);
        assets.heroFaces[i] = LoadGameTexture(assets, TextFormat("images/ui/kurin/face_%s.png", GetFaceName(hero.folder).c_str()));
    }
    for (int i = 0; i < enemyTypeCount; i++)
    {
        assets.enemies[i] = LoadEnemy(assets, GetEnemyDefinition(static_cast<EnemyId>(i)));
    }
    for (const auto &name : enemyIdNames)
    {
        LoadSkills(assets, name.first, name.second);
    }
    for (int i = 0; i < shotCount; i++)
    {
        assets.shots[i] = LoadShotSheet(assets, GetShot(static_cast<ShotId>(i)));
    }

    assets.heartIcon = LoadGameTexture(assets, "images/ui/mini_icons/Icon_03.png");
    assets.shieldIcon = LoadGameTexture(assets, "images/ui/mini_icons/Icon_10.png");
    assets.strengthIcon = LoadGameTexture(assets, "images/ui/kurin/status_strength.png");
    assets.swordIcon = LoadGameTexture(assets, "images/ui/mini_icons/Icon_09.png");
    assets.weakIcon = LoadGameTexture(assets, "images/ui/kurin/status_weak.png");
    assets.vulnerableIcon = LoadGameTexture(assets, "images/ui/kurin/status_vulnerable.png");
    assets.poisonIcon = LoadGameTexture(assets, "images/ui/kurin/status_poison.png");
    assets.burnIcon = LoadGameTexture(assets, "images/ui/kurin/status_burn.png");
    assets.thornsIcon = LoadGameTexture(assets, "images/ui/kurin/status_thorns.png");
    assets.bleedIcon = LoadGameTexture(assets, "images/ui/kurin/status_bleed.png");
    assets.momentumIcon = LoadGameTexture(assets, "images/ui/kurin/status_momentum.png");
    assets.pierceIcon = LoadGameTexture(assets, "images/icons/base/158_impale.png");
    assets.drainIcon = LoadGameTexture(assets, "images/icons/base/169_bleeding.png");
    assets.defendAllIcon = LoadGameTexture(assets, "images/icons/base/159_defense_buff.png");
    assets.chargeIcon = LoadGameTexture(assets, "images/icons/base/238_exclamation_mark_red.png");
    assets.slashIcon = LoadGameTexture(assets, "images/icons/base/153_sword_slash_yellow.png");
    assets.speedHero = LoadGameTexture(assets, "images/ui/kurin/speed_hero.png");
    assets.speedEnemy = LoadGameTexture(assets, "images/ui/kurin/speed_enemy.png");
    assets.dieHero = LoadGameTexture(assets, "images/ui/kurin/die_hero.png");
    assets.dieEnemy = LoadGameTexture(assets, "images/ui/kurin/die_enemy.png");
    assets.dieBlock = LoadGameTexture(assets, "images/ui/kurin/die_block.png");
    assets.dieHeroPips = LoadGameTexture(assets, "images/ui/kurin/die_hero_pips.png");
    assets.dieEnemyPips = LoadGameTexture(assets, "images/ui/kurin/die_enemy_pips.png");
    assets.dieBlockPips = LoadGameTexture(assets, "images/ui/kurin/die_block_pips.png");
    assets.dieEvade = LoadGameTexture(assets, "images/ui/kurin/die_evade.png");
    assets.dieEvadePips = LoadGameTexture(assets, "images/ui/kurin/die_evade_pips.png");
    assets.dieCounter = LoadGameTexture(assets, "images/ui/kurin/die_counter.png");
    assets.dieCounterPips = LoadGameTexture(assets, "images/ui/kurin/die_counter_pips.png");
    assets.dieBroken = LoadGameTexture(assets, "images/ui/kurin/die_broken.png");
    assets.summonIcon = LoadGameTexture(assets, "images/icons/base/137_skull_big.png");
    assets.healAllIcon = LoadGameTexture(assets, "images/icons/base/167_heal.png");
    for (int i = 0; i < cardCount; i++)
    {
        const Card &card = GetCard(static_cast<CardId>(i));
        assets.cardPictures[i] = LoadGameTexture(assets, card.picture.c_str());
    }
    for (int i = 0; i < relicCount; i++)
    {
        assets.relicArt[i] = LoadGameTexture(assets, GetRelic(static_cast<RelicId>(i)).art.c_str());
    }
    assets.goldIcon = LoadGameTexture(assets, "images/icons/base/271_coin_gold.png");

    assets.startRoom = LoadGameTexture(assets, "images/icons/base/276_home.png");
    assets.combatRoom = LoadGameTexture(assets, "images/icons/base/012_steel_sword.png");
    assets.eliteRoom = LoadGameTexture(assets, "images/icons/base/138_skull_small.png");
    assets.shopRoom = LoadGameTexture(assets, "images/icons/base/094_gold_pouch.png");
    assets.eventRoom = LoadGameTexture(assets, "images/icons/base/232_question_mark.png");
    assets.treasureRoom = LoadGameTexture(assets, "images/icons/base/107_chest_big.png");
    assets.restRoom = LoadGameTexture(assets, "images/icons/base/141_fire.png");
    assets.bossRoom = LoadGameTexture(assets, "images/icons/base/137_skull_big.png");
    assets.forgeRoom = LoadGameTexture(assets, "images/icons/base/327_blacksmith_hammer.png");
    assets.shrineRoom = LoadGameTexture(assets, "images/icons/base/139_heart_big.png");
    assets.arenaRoom = LoadGameTexture(assets, "images/icons/base/266_trophy.png");
    assets.mapHero = LoadGameTexture(assets, "images/icons/base/060_steel_helmet.png");

    assets.npcFaces[static_cast<int>(NpcId::Shopkeeper)] = LoadGameTexture(assets, "images/ui/kurin/face_shopkeeper.png");
    assets.npcFaces[static_cast<int>(NpcId::Maiden)] = LoadGameTexture(assets, "images/ui/kurin/face_maiden.png");
    assets.npcFaces[static_cast<int>(NpcId::Traveler)] = LoadGameTexture(assets, "images/ui/kurin/face_traveler.png");
    assets.npcFaces[static_cast<int>(NpcId::Scholar)] = LoadGameTexture(assets, "images/ui/kurin/face_scholar.png");
    assets.npcFaces[static_cast<int>(NpcId::Spring)] = LoadGameTexture(assets, "images/ui/kurin/face_spring.png");
    assets.npcFaces[static_cast<int>(NpcId::Chest)] = LoadGameTexture(assets, "images/ui/kurin/face_chest.png");
    assets.npcFaces[static_cast<int>(NpcId::Veteran)] = LoadGameTexture(assets, "images/ui/kurin/face_veteran.png");
    assets.npcFaces[static_cast<int>(NpcId::Smith)] = LoadGameTexture(assets, "images/ui/kurin/face_smith.png");
    assets.npcFaces[static_cast<int>(NpcId::PoolSpirit)] = LoadGameTexture(assets, "images/ui/kurin/face_pool_spirit.png");
    assets.npcFaces[static_cast<int>(NpcId::Gambler)] = LoadGameTexture(assets, "images/ui/kurin/face_gambler.png");
    assets.npcFaces[static_cast<int>(NpcId::Deserter)] = LoadGameTexture(assets, "images/ui/kurin/face_deserter.png");
    assets.npcFaces[static_cast<int>(NpcId::Imp)] = LoadGameTexture(assets, "images/ui/kurin/face_imp.png");
    assets.npcFaces[static_cast<int>(NpcId::Librarian)] = LoadGameTexture(assets, "images/ui/kurin/face_librarian.png");

    assets.campfireProp = LoadGameTexture(assets, "images/props/campfire.png");
    assets.chestProp = LoadGameTexture(assets, "images/props/chest.png");
    assets.shrineProp = LoadGameTexture(assets, "images/props/shrine_heart.png");
    assets.scrollProp = LoadGameTexture(assets, "images/props/old_books.png");
    assets.waterProp = LoadGameTexture(assets, "images/props/spring.png");
    assets.swordProp = LoadGameTexture(assets, "images/props/old_sword.png");
    assets.anvilProp = LoadGameTexture(assets, "images/props/anvil.png");
    assets.lilyProp = LoadGameTexture(assets, "images/props/lily_pool.png");
    assets.diceProp = LoadGameTexture(assets, "images/props/dice.png");
    assets.bannerProp = LoadGameTexture(assets, "images/props/torn_banner.png");
    assets.contractProp = LoadGameTexture(assets, "images/props/contract.png");
    assets.candleProp = LoadGameTexture(assets, "images/props/candle_books.png");

    assets.lockedMoon = LoadGameTexture(assets, "images/ui/kurin/moon_locked.png");
    assets.bigMoon = LoadGameTexture(assets, "images/ui/kurin/moon_big.png");
    assets.firefly = LoadGameTexture(assets, "images/ui/kurin/firefly.png");
    assets.panelBox = LoadBox(assets, "images/ui/kurin/panel.png", {0, 0, 60, 60}, 12, 12, 3.0f);
    assets.selectFrame = LoadBox(assets, "images/ui/kurin/select.png", {0, 0, 40, 40}, 12, 12, 3.0f);
    assets.walkedStep = LoadGameTexture(assets, "images/ui/kurin/step_walked.png");
    assets.openStep = LoadGameTexture(assets, "images/ui/kurin/step_open.png");
    assets.lockedStep = LoadGameTexture(assets, "images/ui/kurin/step_locked.png");
    assets.hallBack = LoadGameTexture(assets, "images/ui/kurin/hall_back.png");
    assets.hallClasp = LoadGameTexture(assets, "images/ui/kurin/hall_clasp.png");
    assets.hallPanel = LoadBox(assets, "images/ui/kurin/hall_panel.png", {0, 0, 126, 126}, 27, 27, 3.0f);
    assets.hallTitle = LoadBox(assets, "images/ui/kurin/hall_title.png", {0, 0, 126, 34}, 27, 17, 3.0f);
    assets.hallTile = LoadBox(assets, "images/ui/kurin/hall_tile.png", {0, 0, 80, 80}, 10, 10, 3.0f);
    assets.hallTileLit = LoadBox(assets, "images/ui/kurin/hall_tile_on.png", {0, 0, 80, 80}, 10, 10, 3.0f);
    assets.hallButtonNormal = LoadBox(assets, "images/ui/kurin/hall_button.png", {0, 0, 128, 88}, 27, 27, 3.0f);
    assets.hallButtonHover = LoadBox(assets, "images/ui/kurin/hall_button_hover.png", {0, 0, 128, 88}, 27, 27, 3.0f);
    assets.hallButtonPressed = LoadBox(assets, "images/ui/kurin/hall_button_pressed.png", {0, 0, 128, 88}, 27, 27, 3.0f);
    assets.giftGlow = LoadGameTexture(assets, "images/ui/kurin/gift_glow.png");
    assets.boardBox = assets.hallPanel;
    assets.roomStone = LoadGameTexture(assets, "images/ui/kurin/room_stone.png");
    assets.openStone = LoadGameTexture(assets, "images/ui/kurin/room_stone_open.png");
    assets.oldStone = LoadGameTexture(assets, "images/ui/kurin/room_stone_old.png");
    assets.bossGate = LoadGameTexture(assets, "images/ui/kurin/boss_gate.png");
    assets.openBossGate = LoadGameTexture(assets, "images/ui/kurin/boss_gate_open.png");
    assets.targetArrow = LoadGameTexture(assets, "images/ui/cursors/Tick02_Down.png");
    assets.cursor = LoadGameTexture(assets, "images/ui/cursors/Gauntlet.png");
    assets.buttonNormal = LoadBox(assets, "images/ui/kurin/button_normal.png", {0, 0, 64, 28}, 12, 14, 3.0f);
    assets.buttonHover = LoadBox(assets, "images/ui/kurin/button_hover.png", {0, 0, 64, 28}, 12, 14, 3.0f);
    assets.buttonPressed = LoadBox(assets, "images/ui/kurin/button_pressed.png", {0, 0, 64, 28}, 12, 14, 3.0f);
    assets.mainNormal = LoadBox(assets, "images/ui/kurin/main_normal.png", {0, 0, 64, 28}, 12, 14, 3.0f);
    assets.mainHover = LoadBox(assets, "images/ui/kurin/main_hover.png", {0, 0, 64, 28}, 12, 14, 3.0f);
    assets.mainPressed = LoadBox(assets, "images/ui/kurin/main_pressed.png", {0, 0, 64, 28}, 12, 14, 3.0f);
    assets.titleBox = LoadBox(assets, "images/ui/kurin/title.png", {0, 0, 64, 28}, 14, 14, 3.0f);
    assets.healthFrame = LoadBox(assets, "images/ui/kurin/health_frame.png", {0, 0, 16, 6}, 1, 1);
    assets.healthFill = LoadBox(assets, "images/ui/kurin/health_fill.png", {0, 0, 4, 4}, 0, 1);
    assets.healthChange = LoadBox(assets, "images/ui/kurin/health_change.png", {0, 0, 4, 4}, 0, 1);
    assets.speechBox = LoadBox(assets, "images/ui/kurin/speech.png", {0, 0, 24, 12}, 5, 5);
    assets.speechTail = LoadGameTexture(assets, "images/ui/kurin/speech_tail_side.png");
    assets.blockBadge = LoadGameTexture(assets, "images/ui/kurin/block.png");
    assets.menuIcon = LoadGameTexture(assets, "images/ui/kurin/menu.png");
    assets.deckIcon = LoadGameTexture(assets, "images/ui/kurin/deck.png");
    for (int i = 0; i < skillToneCount; i++)
    {
        assets.cardFrames[i] = LoadTonedTexture(assets, "images/ui/kurin/card_attack.png", static_cast<SkillTone>(i));
    }

    LoadAudio(assets.audio);
}

void UnloadAssets(Assets &assets)
{
    for (Texture2D texture : assets.textures)
    {
        if (texture.id != 0)
        {
            UnloadTexture(texture);
        }
    }
    assets.textures.clear();

    UnloadGameFont(assets.font);
    UnloadGameFont(assets.titleFont);

    UnloadAudio(assets.audio);
}
