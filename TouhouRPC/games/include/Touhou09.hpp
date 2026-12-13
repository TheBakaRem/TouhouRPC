#pragma once

#include <cstdint>
#include <string>

#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"


enum class GameModePoFV : std::uint8_t {
    Normal,    // 1P Story mode
    Match,     // Versus mode (either Human v CPU or Human v Human)
    MatchAsP2, // Shikigami v Human
};

class Touhou09 : public TouhouBase {
public:
    explicit Touhou09(PROCESSENTRY32W const& pe32);

    [[nodiscard]] int64_t getClientId() const override { return 717460728990139023; };
    [[nodiscard]] std::string getGameName() const override { return "Touhou 09 - Phantasmagoria of Flower View"; }

    void readDataFromGameProcess() override;

    void setGameDetailsInfo(std::string& details) const override;
    void setGameStateInfo(std::string& info) const override;

    [[nodiscard]] std::string getMidbossName() const override { return notSupported; }
    [[nodiscard]] std::string getBossName() const override { return notSupported; }
    [[nodiscard]] std::string getStageName() const override;
    [[nodiscard]] std::string getBGMName() const override;

private:
    // Current game mode
    GameModePoFV gameMode{ GameModePoFV::Normal };
    // BGM number, correct in music room only
    int bgm{ 0 };
    // Selected stage
    int location{ 0 };
    // Round number
    int roundNum{ 0 };

    struct PlayerData {
        int attempts{ 0 };

        int chara{ 0 };
        int altCol{ 0 };
        int score{ 0 };
        int gameOvers{ 0 };
        int lives{ 0 };
        int wins{ 0 };
    };

    PlayerData p1;
    PlayerData p2;

    // Game addresses, correct for v1.50a
    enum address : TouhouAddress {
        // Menus
        MENU_MODE = 0x004A6A5CL, // 1 byte
        IN_MENU = 0x004A7EC4L, // 1 byte, 0/14 on menu/demo, 4 in game, 12 in replay
        MUSIC_ROOM_POINTER = 0x004AC8C0L, // offset 0x11B74 is music room selection
        MUSIC_ROOM_SELECTION_OFFSET = 0x011B74,

        // General
        DIFFICULTY = 0x004A7EACL,
        STAGE = 0x004A7E8CL,
        LOCATION = 0x004DC690L, // can also be 255 while match begins.
        ROUND_NUMBER = 0x004A7E90L,
        MATCH_MODE_MODE = 0x004A7EA4L, // if == 2, we're in shikigami v human mode and should read from p2 data

        // Player 1
        P1_CHARACTER = 0x004A7DB0L,
        P1_ALT_COLOUR = 0x004A7DC0L,
        P1_STATE_POINTER = 0x004A7DACL,
        P1_ATTEMPTS_REMAINING = 0x02, // 2 bytes
        P1_SCORE_OFFSET = 0x08,
        P1_GAMEOVERS_OFFSET = 0x14,
        P1_LIVES_POINTER = 0x004A7D94L,
        P1_LIVES_OFFSET = 0xA8,
        P1_WIN_COUNT = 0x004A7E98L,

        // Player 2
        P2_CHARACTER = 0x004A7DE8L,
        P2_ALT_COLOUR = 0x004A7DF8L,
        P2_STATE_POINTER = 0x004A7DE4L,
        P2_SCORE_OFFSET = P1_SCORE_OFFSET,
        P2_GAMEOVERS_OFFSET = P1_GAMEOVERS_OFFSET,
        P2_LIVES_POINTER = 0x004A7DCCL,
        P2_LIVES_OFFSET = P1_LIVES_OFFSET,
        P2_WIN_COUNT = 0x004A7E9CL,
    };
};
