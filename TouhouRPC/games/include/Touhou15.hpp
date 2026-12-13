#pragma once

#include <cstdint>
#include <string>

#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"


enum class GameTypeLoLK : uint8_t {
    POINT_DEVICE,
    LEGACY,
};

enum class ExtraBossStateLoLK : uint8_t {
    JUNKO_AND_HECATIA,
    JUNKO,
    HECATIA,
};

class Touhou15 : public TouhouBase {
public:
    explicit Touhou15(PROCESSENTRY32W const& pe32);

    [[nodiscard]] int64_t getClientId() const override { return 712067916862062633; };
    [[nodiscard]] std::string getGameName() const override { return "Touhou 15 - Legacy of Lunatic Kingdom"; }

    void readDataFromGameProcess() override;
    void setSmallImageInfo(std::string& icon, std::string& text) const override;

    [[nodiscard]] std::string getMidbossName() const override;
    [[nodiscard]] std::string getBossName() const override;
    [[nodiscard]] std::string getBGMName() const override;
    [[nodiscard]] std::string getCustomResources() const override;

    bool stateHasChangedSinceLastCheck() override;

private:
    // Game mode
    GameMode gameMode{ GameMode::GAME_MODE_STANDARD };

    // Music number
    int bgm{ 0 };
    
    // LoLK Game type (Pointdevice or Legacy)
    GameTypeLoLK gameType{ GameTypeLoLK::POINT_DEVICE };

    // Game retry count for Pointdevice
    int retryCount{ 0 };

    // Chapter retry count for Pointdevice
    int chapterRetryCount{ 0 };

    // Stage chapter number
    int stageChapter{ 0 };

    // Frames passed in current chapter
    int currentStageChapterFrames{ 0 };

    // Hecatia state, used for boss name update when Junko joins the fray
    ExtraBossStateLoLK extraBossState{ ExtraBossStateLoLK::JUNKO_AND_HECATIA };
    
    // Previous Hecatia state, for checking if it changed since last time
    ExtraBossStateLoLK prevExtraBossState{ ExtraBossStateLoLK::JUNKO_AND_HECATIA };

    // Game addresses, correct in v1.00b
    enum address : TouhouAddress {
        CHARACTER = 0x004E7404L,
        GAME_TYPE = 0x004E9BECL,
        DIFFICULTY = 0x004E7410L,
        STAGE = 0x004E73F0L,
        STAGE_CHAPTER = 0x004E73F8L,
        STAGE_CHAPTER_FRAMES = 0x004E7400L,
        GLOBAL_RETRY_COUNT = 0x004E7594L,
        CHAPTER_RETRY_COUNT = 0x004E75B8L,
        MENU_POINTER = 0x004E9BE0L,
        LIVES = 0x004E7450L,
        BOMBS = 0x004E745CL,
        SCORE = 0x004E740CL,
        GAMEOVERS = 0x004E7414L,
        GAME_MODE = 0x004E9BDCL,
        PRACTICE_SELECT_FLAG = 0x004E7794L, // is set to 16 when practice selected, 32 when spell practice selected, 256 when Pointdevice mode selected, and 0 otherwise, on main menu.
        BGM_STR = 0x00520224L,
    };
};
