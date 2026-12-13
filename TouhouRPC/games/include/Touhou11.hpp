#pragma once

#include <cstdint>
#include <string>

#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"


class Touhou11 : public TouhouBase {
public:
    explicit Touhou11(PROCESSENTRY32W const& pe32);

    [[nodiscard]] int64_t getClientId() const override { return 712067875757752442; };
    [[nodiscard]] std::string getGameName() const override { return "Touhou 11 - Subterranean Animism"; }

    void readDataFromGameProcess() override;

    [[nodiscard]] std::string getMidbossName() const override;
    [[nodiscard]] std::string getBossName() const override;
    [[nodiscard]] std::string getBGMName() const override;
    [[nodiscard]] std::string getCustomResources() const override;

private:
    // Background music
    int bgm{ 0 };

    // Touhou 11 stores power as float values
    float power{ 0.0F };

    // Game addresses, correct for v1.00a
    enum address : TouhouAddress {
        CHARACTER = 0x004A5710L,
        SUB_CHARACTER = 0x004A5714L,
        DIFFICULTY = 0x004A5720L,
        STAGE = 0x004A5728L,
        STAGE_FRAMES = 0x004A5734L,
        GAME_STATE = 0x004A5730L,
        GAME_STATE_FRAMES = 0x004A5738L,
        MENU_POINTER = 0x004A8ECCL, // display state at 0x1C, sub menu selection at 0x30, in sub menu at 0xB0
        ENEMY_STATE = 0x004A8D58L,
        BGM_STR_1 = 0x004C7F8CL, // currently playing or stage theme when in stage
        PRACTICE_FLAG = 0x004A5758L, // 16 when practicing, 0 otherwise
        REPLAY_FLAG = 0x004C3250L, // 2 when watching replay, 1 otherwise
        LIVES = 0x004A5718L,
        POWER = 0x004A56E8L, // integer, divide by 20 to get actual power value
        SCORE = 0x004A56E4L,
        GAMEOVERS = 0x004A573CL,
    };
};

