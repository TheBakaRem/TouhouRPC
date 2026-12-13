#pragma once

#include <cstdint>
#include <string>

#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"

class Touhou13 : public TouhouBase {
public:
    explicit Touhou13(PROCESSENTRY32W const& pe32);

    [[nodiscard]] int64_t getClientId() const override { return 712836601407078410; };
    [[nodiscard]] std::string getGameName() const override { return "Touhou 13 - Ten Desires"; }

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

    // Game addresses, correct for v1.00c
    enum address : TouhouAddress {
        MENU_POINTER = 0x004C22E0L, // offsets and data detailed in code
        CHARACTER = 0x004BE7B8L,
        DIFFICULTY = 0x004BE7C4L,
        BGM_STR = 0x004E13C0L,
        ENEMY_STATE = 0x004BE824L,
        SPELL_CARD_ID = 0x004BE7D4L,
        LIVES = 0x004BE7F4L,
        BOMBS = 0x004BE800L,
        STAGE = 0x004BE81CL,
        GAME_MODE = 0x004DC670L,
        SCORE = 0x004BE7C0L,
        GAMEOVERS = 0x004BE7C8L,
        PRACTICE_SELECT_FLAG = 0x004BE830L, // is set to 16 when practice selected, 32 when spell practice selected, and 0 otherwise, on main menu.
    };
};
