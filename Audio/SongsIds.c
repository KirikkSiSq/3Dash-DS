
#ifndef THREEDASH_DS_AUDIO_DATABASE_H
#define THREEDASH_DS_AUDIO_DATABASE_H

/*
 * 3Dash DS - Audio Database
 * Total assets: 28
 * IDs: 1-28
 */

typedef enum {
    // Misc
    AUDIO_MENU_LOOP = 1,
    AUDIO_PRACTICE = 2,

    // Main Levels
    AUDIO_DELIGHTFUL_DANCE = 3,
    AUDIO_OVERWORLD = 4,
    AUDIO_BLIP_STREAM = 5,
    AUDIO_MTA = 6,
    AUDIO_ELECTROBRAWL = 7,
    AUDIO_THE_SHADOW_SIEGE = 8,
    AUDIO_SUS_CONFUSION = 9,

    // Extra Levels
    AUDIO_AMP_IT_UP = 10,
    AUDIO_COSMIC_GROWL = 11,
    AUDIO_MOON_RAIDERS = 12,

    // Editor Bonus Songs
    AUDIO_BRIGHT_BATTLE = 13,
    AUDIO_DEVASTATION = 14,
    AUDIO_GRASSY_ARCHIPELAGO = 15,
    AUDIO_GRASSY_ARCHIPELAGO_AT_NIGHT = 16,
    AUDIO_ICECASTLE_QUARREL = 17,
    AUDIO_ICE_CORE = 18,
    AUDIO_KING_GLOOP = 19,
    AUDIO_LET_THE_HEIST_BEGIN = 20,
    AUDIO_LUMINANCE = 21,
    AUDIO_METAL_SOUL = 22,
    AUDIO_OVERPOWERED = 23,
    AUDIO_VOLCANO_MELTDOWN = 24,

    // Sound Effects
    SFX_BUTTON_CLICK = 25,
    SFX_DEATH = 26,
    SFX_END = 27,
    SFX_LEVEL_PLAY = 28

} AudioID;

typedef enum {
    AUDIO_TYPE_MISC,
    AUDIO_TYPE_MAIN_LEVEL,
    AUDIO_TYPE_EXTRA_LEVEL,
    AUDIO_TYPE_EDITOR_BONUS,
    AUDIO_TYPE_SFX
} AudioCategory;

typedef struct {
    AudioID id;
    const char *name;
    const char *filePath;
    AudioCategory category;
} AudioInfo;

static const AudioInfo AUDIO_DATABASE[] = {

    // Misc
    { 1, "Menu Loop",
      "3Dash-DS\\Audio\\Misc\\MenuLoop.wav",
      AUDIO_TYPE_MISC },

    { 2, "Practice",
      "3Dash-DS\\Audio\\Misc\\Practice.wav",
      AUDIO_TYPE_MISC },

    // Main Levels
    { 3, "Delightful Dance",
      "3Dash-DS\\Audio\\MainLevels\\DelightfulDance.wav",
      AUDIO_TYPE_MAIN_LEVEL },

    { 4, "Overworld",
      "3Dash-DS\\Audio\\MainLevels\\Overworld.wav",
      AUDIO_TYPE_MAIN_LEVEL },

    { 5, "BlipStream",
      "3Dash-DS\\Audio\\MainLevels\\BlipStream.wav",
      AUDIO_TYPE_MAIN_LEVEL },

    { 6, "MTA",
      "3Dash-DS\\Audio\\MainLevels\\MTA.wav",
      AUDIO_TYPE_MAIN_LEVEL },

    { 7, "Electrobrawl",
      "3Dash-DS\\Audio\\MainLevels\\Electrobrawl.wav",
      AUDIO_TYPE_MAIN_LEVEL },

    { 8, "The Shadow Siege",
      "3Dash-DS\\Audio\\MainLevels\\TheShadowSiege.wav",
      AUDIO_TYPE_MAIN_LEVEL },

    { 9, "SusConfusion",
      "3Dash-DS\\Audio\\MainLevels\\SusConfusion.wav",
      AUDIO_TYPE_MAIN_LEVEL },

    // Extra Levels
    { 10, "Amp It Up",
      "3Dash-DS\\Audio\\MainLevels\\AmpItUp.wav",
      AUDIO_TYPE_EXTRA_LEVEL },

    { 11, "Cosmic Growl",
      "3Dash-DS\\Audio\\MainLevels\\CosmicGrowl.wav",
      AUDIO_TYPE_EXTRA_LEVEL },

    { 12, "Moon Raiders",
      "3Dash-DS\\Audio\\MainLevels\\MoonRaiders.wav",
      AUDIO_TYPE_EXTRA_LEVEL },

    // Editor Bonus Songs
    { 13, "Bright Battle",
      "3Dash-DS\\Audio\\EditorSongs\\BrightBattle.wav",
      AUDIO_TYPE_EDITOR_BONUS },

    { 14, "Devastation",
      "3Dash-DS\\Audio\\EditorSongs\\Devastation.wav",
      AUDIO_TYPE_EDITOR_BONUS },

    { 15, "Grassy Archipelago",
      "3Dash-DS\\Audio\\EditorSongs\\GrassyArchipelago.wav",
      AUDIO_TYPE_EDITOR_BONUS },

    { 16, "Grassy Archipelago At Night",
      "3Dash-DS\\Audio\\EditorSongs\\GrassyArchipelagoAtNight.wav",
      AUDIO_TYPE_EDITOR_BONUS },

    { 17, "Icecastle Quarrel",
      "3Dash-DS\\Audio\\EditorSongs\\Icecastle Quarrel.wav",
      AUDIO_TYPE_EDITOR_BONUS },

    { 18, "IceCore",
      "3Dash-DS\\Audio\\EditorSongs\\IceCore.wav",
      AUDIO_TYPE_EDITOR_BONUS },

    { 19, "KingGloop",
      "3Dash-DS\\Audio\\EditorSongs\\KingGloop.wav",
      AUDIO_TYPE_EDITOR_BONUS },

    { 20, "Let The Heist Begin (aka Hexagon Force 2)",
      "3Dash-DS\\Audio\\EditorSongs\\LetTheHeistBegin(akaHexagonForce2).wav",
      AUDIO_TYPE_EDITOR_BONUS },

    { 21, "Luminance",
      "3Dash-DS\\Audio\\EditorSongs\\Luminance.wav",
      AUDIO_TYPE_EDITOR_BONUS },

    { 22, "MetalSoul",
      "3Dash-DS\\Audio\\EditorSongs\\MetalSoul.wav",
      AUDIO_TYPE_EDITOR_BONUS },

    { 23, "Overpowered",
      "3Dash-DS\\Audio\\EditorSongs\\Overpowered.wav",
      AUDIO_TYPE_EDITOR_BONUS },

    { 24, "VolcanoMeltdown",
      "3Dash-DS\\Audio\\EditorSongs\\VolcanoMeltdown.wav",
      AUDIO_TYPE_EDITOR_BONUS },

    // Sound Effects
    { 25, "Button Click",
      "3Dash-DS\\Audio\\Sound Effects\\ButtonClick.wav",
      AUDIO_TYPE_SFX },

    { 26, "Death",
      "3Dash-DS\\Audio\\Sound Effects\\Death.wav",
      AUDIO_TYPE_SFX },

    { 27, "End",
      "3Dash-DS\\Audio\\Sound Effects\\End.wav",
      AUDIO_TYPE_SFX },

    { 28, "Level Play",
      "3Dash-DS\\Audio\\Sound Effects\\LevelPlay.wav",
      AUDIO_TYPE_SFX }
};

#define AUDIO_DATABASE_COUNT \
    (sizeof(AUDIO_DATABASE) / sizeof(AUDIO_DATABASE[0]))

#endif
