#pragma once

#include <cstdint>
#include <string>

#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"


class Touhou16 : public TouhouBase {
public:
    explicit Touhou16(PROCESSENTRY32W const& pe32);
    
    [[nodiscard]] int64_t getClientId() const override { return 712067956481458197; };
    [[nodiscard]] std::string getGameName() const override { return "Touhou 16 - Hidden Stars in Four Seasons"; }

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

    // Game addresses, correct for v1.00a
    enum address : TouhouAddress {
        CHARACTER = 0x004A57A4L,
        SUB_CHARACTER = 0x004A57ACL,
        DIFFICULTY = 0x004A57B4L,
        STAGE = 0x004A5790,
        MENU_POINTER = 0x004A6F20L,
        BGM_STR = 0x004DC0F0L,
        ENEMY_STATE_POINTER = 0x004A6D98L, // State pointer, add 0x1BC8 to get the boss state
        SPELL_CARD_ID = 0x004A57C8,
        LIVES = 0x004A57F4L,
        BOMBS = 0x004A5800L,
        SCORE = 0x004A57B0L,
        GAMEOVERS = 0x004A57B8L,
        GAME_MODE = 0x004A6F1CL,
        PRACTICE_SELECT_FLAG = 0x004A5BECL, // is set to 16 when practice selected, 32 when spell practice selected, and 0 otherwise, on main menu.
    };
};
