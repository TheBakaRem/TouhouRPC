#pragma once

#include <cstdint>
#include <string>

#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"


class Touhou17 : public TouhouBase {
public:
    explicit Touhou17(PROCESSENTRY32W const& pe32);
    
    [[nodiscard]] int64_t getClientId() const override { return 712071166143234109; };
    [[nodiscard]] std::string getGameName() const override { return "Touhou 17 - Wily Beast and Weakest Creature"; }

    void readDataFromGameProcess() override;

    [[nodiscard]] std::string getMidbossName() const override;
    [[nodiscard]] std::string getBossName() const override;
    [[nodiscard]] std::string getSpellCardName() const override;
    [[nodiscard]] std::string getBGMName() const override;

private:
    // Selected Spell Card in practice mode
    int spellCardID{ 0 };

    // Game mode
    GameMode gameMode{ GameMode::GAME_MODE_STANDARD };

    // Music number
    int bgm{ 0 };

    // Game addresses, correct for v1.00b
    enum address : TouhouAddress {
        CHARACTER = 0x004B59F4L,
        SUB_CHARACTER = 0x004B59F8L,
        DIFFICULTY = 0x004B5A00L,
        STAGE = 0x004B59DCL,
        MENU_POINTER = 0x004B77F0L,
        BGM_STR = 0x00526B08L,
        ENEMY_STATE_POINTER = 0x004B76A0L,
        STAGE_STATE = 0x004B59E4L,
        SPELL_CARD_ID = 0x004B5A14L,
        LIVES = 0x004B5A40L,
        BOMBS = 0x004B5A4CL,
        SCORE = 0x004B59FCL,
        GAMEOVERS = 0x004B5A04L,
        GAME_MODE = 0x004B77ECL,
        PRACTICE_SELECT_FLAG = 0x004B59C8L, // is set to 16 when practice selected, 32 when spell practice selected, and 0 otherwise, on main menu.
    };
};
