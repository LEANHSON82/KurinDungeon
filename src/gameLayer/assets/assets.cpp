#include "assets.h"
#include "cards/cardDatabase.h"
#include "relics/relicDatabase.h"

static const char *ResourcePath(const char *file)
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

static BoxImage LoadBox(Assets &assets, const char *file, Rectangle part, float cornerX, float cornerY)
{
    BoxImage box;
    box.texture = LoadGameTexture(assets, file);
    box.part = part;
    box.cornerX = cornerX;
    box.cornerY = cornerY;
    return box;
}

static Scene LoadScene(Assets &assets, const char *name)
{
    Scene scene;
    scene.backdrop = LoadGameTexture(assets, TextFormat("images/backgrounds/%s_back.png", name));
    scene.ground = LoadGameTexture(assets, TextFormat("images/backgrounds/%s_ground.png", name));
    return scene;
}

static Scene LoadFlatScene(Assets &assets, const char *name)
{
    Scene scene;
    scene.backdrop = LoadGameTexture(assets, TextFormat("images/backgrounds/%s.png", name));
    return scene;
}

static SpriteSheet LoadSheet(Assets &assets, const char *character, const char *animation)
{
    SpriteSheet sheet;
    sheet.texture = LoadGameTexture(assets, TextFormat("images/characters/%s/%s.png", character, animation));
    sheet.shadow = LoadGameTexture(assets, TextFormat("images/characters/%s/shadow_only/%s.png", character, animation));
    sheet.frameCount = sheet.texture.width / spriteFrameSize;
    return sheet;
}

static CharacterSprites LoadCharacter(Assets &assets, const char *character, const char *idle = "idle", const char *attack = "attack01")
{
    CharacterSprites sprites;
    sprites.idle = LoadSheet(assets, character, idle);
    sprites.attack = LoadSheet(assets, character, attack);
    sprites.hurt = LoadSheet(assets, character, "hurt");
    sprites.death = LoadSheet(assets, character, "death");
    return sprites;
}

static CharacterSprites LoadBlockingCharacter(Assets &assets, const char *character)
{
    CharacterSprites sprites = LoadCharacter(assets, character);
    sprites.block = LoadSheet(assets, character, "block");
    return sprites;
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

static Sound LoadOptionalSound(const char *file)
{
    const char *path = ResourcePath(file);
    if (!FileExists(path))
    {
        return Sound{};
    }
    return LoadSound(path);
}

static Music LoadOptionalMusic(const char *file)
{
    const char *path = ResourcePath(file);
    if (!FileExists(path))
    {
        return Music{};
    }
    return LoadMusicStream(path);
}

static void UnloadOptionalMusic(Music &music)
{
    if (IsMusicReady(music))
    {
        UnloadMusicStream(music);
    }
}

static void UnloadOptionalSound(Sound &sound)
{
    if (IsSoundReady(sound))
    {
        UnloadSound(sound);
    }
}

void LoadAssets(Assets &assets)
{
    assets.font = LoadGameFont("fonts/kurin_pixel.ttf", mainFontSize);
    assets.titleFont = LoadGameFont("fonts/kurin_pixel.ttf", titleFontSize);
    assets.logo = LoadGameTexture(assets, "images/branding/kurin-logo.png");
    assets.splash = LoadGameTexture(assets, "images/branding/kurin-splash.png");

    assets.forest = LoadScene(assets, "forest");
    assets.autumnForest = LoadScene(assets, "autumn_forest");
    assets.duskField = LoadScene(assets, "dusk_field");
    assets.desert = LoadScene(assets, "desert");
    assets.cave = LoadScene(assets, "cave");
    assets.lagoon = LoadScene(assets, "lagoon");
    assets.heroForest = LoadFlatScene(assets, "hero_forest");
    assets.ruinsGate = LoadFlatScene(assets, "ruins_gate");
    assets.dungeon = LoadFlatScene(assets, "dungeon");
    assets.graveyard = LoadFlatScene(assets, "graveyard");

    assets.knight = LoadBlockingCharacter(assets, "kurin_knight");
    assets.archer = LoadCharacter(assets, "kurin_archer");
    assets.wizard = LoadCharacter(assets, "kurin_wizard");
    assets.slime = LoadCharacter(assets, "slime");
    assets.armoredOrc = LoadBlockingCharacter(assets, "armored_orc");
    assets.eliteOrc = LoadCharacter(assets, "elite_orc");
    assets.armoredAxeman = LoadCharacter(assets, "armored_axeman");
    assets.necromancer = LoadCharacter(assets, "necromancer");
    assets.bat = LoadCharacter(assets, "bat", "flying");
    assets.skeleton = LoadBlockingCharacter(assets, "skeleton");
    assets.werewolf = LoadCharacter(assets, "werewolf");
    assets.orc = LoadCharacter(assets, "orc");
    assets.skeletonArcher = LoadCharacter(assets, "skeleton_archer", "idle", "attack");
    assets.armoredSkeleton = LoadCharacter(assets, "armored_skeleton");
    assets.deserter = LoadCharacter(assets, "swordsman");
    assets.mercenary = LoadBlockingCharacter(assets, "knight");
    assets.orcRider = LoadBlockingCharacter(assets, "orc_rider");
    assets.greatswordSkeleton = LoadCharacter(assets, "greatsword_skeleton");
    assets.blackLancer = LoadCharacter(assets, "lancer");
    assets.werebear = LoadCharacter(assets, "werebear");

    assets.heartIcon = LoadGameTexture(assets, "images/ui/mini_icons/Icon_03.png");
    assets.shieldIcon = LoadGameTexture(assets, "images/ui/mini_icons/Icon_10.png");
    assets.starIcon = LoadGameTexture(assets, "images/ui/mini_icons/Icon_01.png");
    assets.strengthIcon = LoadGameTexture(assets, "images/ui/kurin/status_strength.png");
    assets.swordIcon = LoadGameTexture(assets, "images/ui/mini_icons/Icon_09.png");
    assets.weakIcon = LoadGameTexture(assets, "images/ui/kurin/status_weak.png");
    assets.vulnerableIcon = LoadGameTexture(assets, "images/ui/kurin/status_vulnerable.png");
    assets.poisonIcon = LoadGameTexture(assets, "images/ui/kurin/status_poison.png");
    assets.burnIcon = LoadGameTexture(assets, "images/ui/kurin/status_burn.png");
    assets.thornsIcon = LoadGameTexture(assets, "images/ui/kurin/status_thorns.png");
    assets.fortressIcon = LoadGameTexture(assets, "images/ui/kurin/status_fortress.png");
    assets.pierceIcon = LoadGameTexture(assets, "images/icons/base/158_impale.png");
    assets.drainIcon = LoadGameTexture(assets, "images/icons/base/169_bleeding.png");
    assets.defendAllIcon = LoadGameTexture(assets, "images/icons/base/159_defense_buff.png");
    assets.chargeIcon = LoadGameTexture(assets, "images/icons/base/238_exclamation_mark_red.png");
    assets.summonIcon = LoadGameTexture(assets, "images/icons/base/137_skull_big.png");
    assets.healAllIcon = LoadGameTexture(assets, "images/icons/base/167_heal.png");
    for (int i = 0; i < cardCount; i++)
    {
        const Card &card = GetCard(static_cast<CardId>(i));
        assets.cardIcons[i] = LoadGameTexture(assets, card.icon.c_str());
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

    assets.heroFaces[static_cast<int>(CharacterId::Knight)] = LoadGameTexture(assets, "images/ui/kurin/face_knight.png");
    assets.heroFaces[static_cast<int>(CharacterId::Archer)] = LoadGameTexture(assets, "images/ui/kurin/face_archer.png");
    assets.heroFaces[static_cast<int>(CharacterId::Wizard)] = LoadGameTexture(assets, "images/ui/kurin/face_wizard.png");
    assets.npcFaces[static_cast<int>(NpcId::Shopkeeper)] = LoadGameTexture(assets, "images/ui/kurin/face_shopkeeper.png");
    assets.npcFaces[static_cast<int>(NpcId::Maiden)] = LoadGameTexture(assets, "images/ui/kurin/face_maiden.png");
    assets.npcFaces[static_cast<int>(NpcId::Traveler)] = LoadGameTexture(assets, "images/ui/kurin/face_traveler.png");
    assets.npcFaces[static_cast<int>(NpcId::Scholar)] = LoadGameTexture(assets, "images/ui/kurin/face_scholar.png");
    assets.npcFaces[static_cast<int>(NpcId::Spring)] = LoadGameTexture(assets, "images/ui/kurin/face_spring.png");
    assets.npcFaces[static_cast<int>(NpcId::Chest)] = LoadGameTexture(assets, "images/ui/kurin/face_chest.png");
    assets.npcFaces[static_cast<int>(NpcId::Veteran)] = LoadGameTexture(assets, "images/ui/kurin/face_veteran.png");

    assets.campfireProp = LoadGameTexture(assets, "images/props/campfire.png");
    assets.chestProp = LoadGameTexture(assets, "images/props/chest.png");
    assets.shrineProp = LoadGameTexture(assets, "images/props/shrine_heart.png");
    assets.scrollProp = LoadGameTexture(assets, "images/props/old_books.png");
    assets.waterProp = LoadGameTexture(assets, "images/props/spring.png");
    assets.swordProp = LoadGameTexture(assets, "images/props/old_sword.png");

    assets.windowBox = LoadBox(assets, "images/ui/kurin/window.png", {0, 0, 46, 46}, 7, 7);
    assets.tileBox = LoadBox(assets, "images/ui/kurin/tile.png", {0, 0, 16, 16}, 5, 5);
    assets.openTileBox = LoadBox(assets, "images/ui/kurin/tile_open.png", {0, 0, 16, 16}, 5, 5);
    assets.ribbonBox = LoadBox(assets, "images/ui/kurin/ribbon.png", {0, 0, 60, 16}, 9, 6);
    assets.tooltipBox = LoadBox(assets, "images/ui/kurin/tooltip.png", {0, 0, 40, 28}, 4, 4);
    assets.rowBox = LoadBox(assets, "images/ui/kurin/row.png", {0, 0, 40, 28}, 4, 4);
    assets.boardBox = LoadBox(assets, "images/ui/kurin/board.png", {0, 0, 64, 64}, 8, 8);
    assets.targetArrow = LoadGameTexture(assets, "images/ui/cursors/Tick02_Down.png");
    assets.cursor = LoadGameTexture(assets, "images/ui/cursors/Gauntlet.png");
    assets.divider = LoadGameTexture(assets, "images/ui/kurin/divider.png");
    assets.orbEmpty = LoadGameTexture(assets, "images/ui/kurin/orb_empty.png");
    assets.orbHealth = LoadGameTexture(assets, "images/ui/kurin/orb_health.png");
    assets.orbGold = LoadGameTexture(assets, "images/ui/kurin/orb_gold.png");
    assets.leftOrbFrame = LoadGameTexture(assets, "images/ui/kurin/orb_frame_left.png");
    assets.rightOrbFrame = LoadGameTexture(assets, "images/ui/kurin/orb_frame_right.png");
    assets.buttonNormal = LoadBox(assets, "images/ui/kurin/button_normal.png", {0, 0, 40, 13}, 4, 4);
    assets.buttonHover = LoadBox(assets, "images/ui/kurin/button_hover.png", {0, 0, 40, 13}, 4, 4);
    assets.buttonPressed = LoadBox(assets, "images/ui/kurin/button_pressed.png", {0, 0, 40, 13}, 4, 4);
    assets.mainButtonNormal = LoadBox(assets, "images/ui/kurin/button_main_normal.png", {0, 0, 40, 13}, 4, 4);
    assets.mainButtonHover = LoadBox(assets, "images/ui/kurin/button_main_hover.png", {0, 0, 40, 13}, 4, 4);
    assets.mainButtonPressed = LoadBox(assets, "images/ui/kurin/button_main_pressed.png", {0, 0, 40, 13}, 4, 4);
    assets.healthFrame = LoadBox(assets, "images/ui/kurin/health_frame.png", {0, 0, 40, 9}, 4, 4);
    assets.healthFill = LoadBox(assets, "images/ui/kurin/health_fill.png", {0, 0, 24, 5}, 0, 0);
    assets.selectFrame = LoadBox(assets, "images/ui/kurin/select.png", {0, 0, 36, 32}, 4, 4);
    assets.speechBox = LoadBox(assets, "images/ui/kurin/speech.png", {0, 0, 36, 12}, 4, 4);
    assets.speechTail = LoadGameTexture(assets, "images/ui/kurin/speech_tail_side.png");
    assets.costSlot = LoadGameTexture(assets, "images/ui/kurin/cost.png");
    assets.costSlotLocked = LoadGameTexture(assets, "images/ui/kurin/cost_locked.png");
    assets.energyFull = LoadGameTexture(assets, "images/ui/kurin/energy.png");
    assets.energyEmpty = LoadGameTexture(assets, "images/ui/kurin/energy_empty.png");
    assets.attackFrame = LoadGameTexture(assets, "images/ui/kurin/card_attack.png");
    assets.skillFrame = LoadGameTexture(assets, "images/ui/kurin/card_skill.png");
    assets.powerFrame = LoadGameTexture(assets, "images/ui/kurin/card_power.png");
    assets.redBar = LoadGameTexture(assets, "images/ui/sliders_bars/Slider01_Bar02.png");
    assets.tealBar = LoadGameTexture(assets, "images/ui/sliders_bars/Slider01_Bar01.png");
    assets.orangeBar = LoadGameTexture(assets, "images/ui/sliders_bars/Slider01_Bar03.png");

    assets.playCard = LoadOptionalSound("sounds/play_card.wav");
    assets.hit = LoadOptionalSound("sounds/hit.wav");
    assets.block = LoadOptionalSound("sounds/block.wav");
    assets.victory = LoadOptionalSound("sounds/victory.wav");
    assets.defeat = LoadOptionalSound("sounds/defeat.wav");
    assets.click = LoadOptionalSound("sounds/click.ogg");
    assets.hover = LoadOptionalSound("sounds/click.ogg");
    assets.coin = LoadOptionalSound("sounds/coin.ogg");
    assets.heal = LoadOptionalSound("sounds/heal.ogg");
    assets.relic = LoadOptionalSound("sounds/relic.ogg");

    assets.menuMusic = LoadOptionalMusic("music/menu.ogg");
    assets.mapMusic = LoadOptionalMusic("music/map.ogg");
    assets.battleMusic = LoadOptionalMusic("music/battle.ogg");
    assets.bossMusic = LoadOptionalMusic("music/boss.ogg");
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

    UnloadOptionalSound(assets.playCard);
    UnloadOptionalSound(assets.hit);
    UnloadOptionalSound(assets.block);
    UnloadOptionalSound(assets.victory);
    UnloadOptionalSound(assets.defeat);
    UnloadOptionalSound(assets.click);
    UnloadOptionalSound(assets.hover);
    UnloadOptionalSound(assets.coin);
    UnloadOptionalSound(assets.heal);
    UnloadOptionalSound(assets.relic);

    UnloadOptionalMusic(assets.menuMusic);
    UnloadOptionalMusic(assets.mapMusic);
    UnloadOptionalMusic(assets.battleMusic);
    UnloadOptionalMusic(assets.bossMusic);
}
