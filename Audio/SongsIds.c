
#ifndef THREE_DASH_DS_SONGS_IDS_H
#define THREE_DASH_DS_SONGS_IDS_H

/*
 * 3Dash DS - Song ID Database
 *
 * Maps each song ID to its WAV file path.
 * Used by the level database and audio system.
 *
 * IMPORTANT:
 * These are project-defined IDs, not NitroSDK SDAT sequence IDs.
 */

typedef enum {
    SONG_MENU_LOOP       = 1,
    SONG_PRACTICE        = 2,

    // Main Levels
    SONG_DELIGHTFUL_DANCE = 3,
    SONG_OVERWORLD        = 4,
    SONG_BLIP_STREAM      = 5,
    SONG_MTA              = 6,
    SONG_ELECTROBRAWL     = 7,
    SONG_THE_SHADOW_SIEGE = 8,

    // Extra Levels
    SONG_AMP_IT_UP        = 9,
    SONG_COSMIC_GROWL     = 10,
    SONG_MOON_RAIDERS     = 11

} SongID;

typedef struct {
    SongID id;
    const char *name;
    const char *filePath;
} SongInfo;

static const SongInfo SONG_DATABASE[] = {
    { SONG_MENU_LOOP,        "Menu Loop",        "3Dash-DS/Audio/Misc/MenuLoop.wav" },
    { SONG_PRACTICE,         "Practice",         "3Dash-DS/Audio/Misc/Practice.wav" },

    { SONG_DELIGHTFUL_DANCE, "Delightful Dance", "3Dash-DS/Audio/MainLevels/DelightfulDance.wav" },
    { SONG_OVERWORLD,        "Overworld",        "3Dash-DS/Audio/MainLevels/Overworld.wav" },
    { SONG_BLIP_STREAM,      "BlipStream",       "3Dash-DS/Audio/MainLevels/BlipStream.wav" },
    { SONG_MTA,              "MTA",              "3Dash-DS/Audio/MainLevels/MTA.wav" },
    { SONG_ELECTROBRAWL,     "Electrobrawl",     "3Dash-DS/Audio/MainLevels/Electrobrawl.wav" },
    { SONG_THE_SHADOW_SIEGE, "The Shadow Siege", "3Dash-DS/Audio/MainLevels/TheShadowSiege.wav" },

    { SONG_AMP_IT_UP,        "Amp It Up",        "3Dash-DS/Audio/MainLevels/AmpItUp.wav" },
    { SONG_COSMIC_GROWL,     "Cosmic Growl",     "3Dash-DS/Audio/MainLevels/CosmicGrowl.wav" },
    { SONG_MOON_RAIDERS,     "Moon Raiders",     "3Dash-DS/Audio/MainLevels/MoonRaiders.wav" }
};

#define SONG_DATABASE_COUNT \
    (sizeof(SONG_DATABASE) / sizeof(SONG_DATABASE[0]))

#endif // THREE_DASH_DS_SONGS_IDS_H
