#pragma once

#include <cstdint>
#include <string>

#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"


class Touhou08 : public TouhouBase {
public:
    explicit Touhou08(PROCESSENTRY32W const& pe32);

    [[nodiscard]] int64_t getClientId() const override { return 712068017172905984; };
    [[nodiscard]] std::string getGameName() const override { return "Touhou 08 - Imperishable Night"; }

    void readDataFromGameProcess() override;

    [[nodiscard]] std::string getStageName() const override;
    [[nodiscard]] std::string getMidbossName() const override;
    [[nodiscard]] std::string getBossName() const override;
    [[nodiscard]] std::string getSpellCardName() const override;
    [[nodiscard]] std::string getBGMName() const override;

private:
    // Is a boss / midboss?
    bool isBoss{ false };
    // How many times isBoss has changed
    int bossStateChange{ 0 };
    // To compare with stageFrames, >0 -> in-game 
    int oldStageFrames{ 0 };
    // Current spell card ID, for use in Spell Card Practice mode
    int spellCardID{ 0 };
    // BGM number, correct in music room only 
    int bgm{ 0 };

    // Game addresses, correct for v1.00d
    enum address : TouhouAddress {
        CHARACTER = 0x0164D0B1, // 2 byte
        DIFFICULTY = 0x0160F538, // 1 byte
        SCORE = 0x0160F510,
        STAGE = 0x004E4850,
        BOSS_APPEARANCE = 0x018B89B8, // 1 byte
        SPELL_CARD_ID = 0x004EA678, // 4 bytes (even if only 1 byte is used, the game writes/reads it as dword)

        // unlike the one above, this is set before the spell begins in spellprac
        // (probably used by ECL script to tell which spell to even start)
        SPELLPRAC_CARD_ID = 0x0164D0B8, // 2 bytes

        STAGE_FRAMES = 0x0164D0AC,
        MUSIC_ROOM_CURSOR = 0x017CF53CL,
        MUSIC_ROOM_TRACK = 0x017CF540L, // the actually playing track

        MENU_MODE = 0x017CE8B0L, // 1 on most menus, 2 in-game, 5 in player data, 8 in music room

        // 1 byte bitset
        // when in practice mode (including on main menu), bit 0 is set
        // when on title screen demo, bits 1 and 3 are set (3 for being a replay)
        // when unpaused, bit 2 is set
        // when in replay, bit 3 is set
        // when the boss is present in spell practice, bit 8 is set. this is kind of unreliable since it goes away if the boss is killed
        // otherwise, none set
        STAGE_MODE = 0x0164D0B4L,
        STAGE_MODE_PRACTICE_FLAG = 0x0001,
        STAGE_MODE_DEMO_FLAG = 0x0002,
        STAGE_MODE_PAUSE_FLAG = 0x0004,
        STAGE_MODE_REPLAY_FLAG = 0x0008,
        STAGE_MODE_SPELL_PRACTICE_FLAG = 0x4000,

        PLAYER_POINTER = 0x0160F510L, // score at offset 00 (int); lives at offset 74 (float); bombs at offset 80 (float); game overs offset 28 (byte)
    };
};
