#include "Touhou11.hpp"

#include <regex>
#include <string>

#include "Enums.hpp"
#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"


Touhou11::Touhou11(PROCESSENTRY32W const& pe32) : TouhouBase(pe32) {}

void Touhou11::readDataFromGameProcess() {
    // The BGM playing will be used to determine a lot of things
    const std::string bgm_playing = ReadProcessMemoryString(processHandle, BGM_STR_1, 20);

    // Get music number value "YY" from BGM string name "thXX_YY.wav"
    const std::regex reg(R"((bgm/)?th\d+_(\d+).wav)");
    std::smatch matches;
    if (std::regex_search(bgm_playing, matches, reg)) {
        bgm = std::stoi(matches.str(2));
    }

    // Character
    character = ReadProcessMemoryInt(processHandle, CHARACTER);
    switch (character) {
        default:
        case 0: state.character = Character::Reimu; break;
        case 1: state.character = Character::Marisa; break;
    }

    // Teammate
    const int subCharacter = ReadProcessMemoryInt(processHandle, SUB_CHARACTER);
    switch (subCharacter) {
        default:
        case 0: state.subCharacter = (state.character == Character::Reimu) ? SubCharacter::AndYukari : SubCharacter::AndAlice; break;
        case 1: state.subCharacter = (state.character == Character::Reimu) ? SubCharacter::AndSuika : SubCharacter::AndPatchouli; break;
        case 2: state.subCharacter = (state.character == Character::Reimu) ? SubCharacter::AndAya : SubCharacter::AndNitori; break;
    }

    // Difficulty
    difficulty = ReadProcessMemoryInt(processHandle, DIFFICULTY);
    switch (difficulty) {
        default:
        case 0: state.difficulty = Difficulty::Easy; break;
        case 1: state.difficulty = Difficulty::Normal; break;
        case 2: state.difficulty = Difficulty::Hard; break;
        case 3: state.difficulty = Difficulty::Lunatic; break;
        case 4: state.difficulty = Difficulty::Extra; break;
    }

    // Stage
    stage = ReadProcessMemoryInt(processHandle, STAGE);

    // Stage (number of frames in this stage)
    stageFrames = ReadProcessMemoryInt(processHandle, STAGE_FRAMES);

    // Game state
    gameState = ReadProcessMemoryInt(processHandle, GAME_STATE);

    // Game state (number of frames in this current state)
    gameStateFrames = ReadProcessMemoryInt(processHandle, GAME_STATE_FRAMES);

    // Menu state
    const TouhouAddress menuPtr = ReadProcessMemoryInt(processHandle, MENU_POINTER); // Get menu class address
    if (menuPtr != 0) {
        // In the main menu
        state.gameState = GameState::MainMenu;

        const int inSubMenu = ReadProcessMemoryInt(processHandle, (menuPtr + 0xB0));
        if (inSubMenu != 0) {
            const int subMenuSelection = ReadProcessMemoryInt(processHandle, (menuPtr + 0x30));
            switch (subMenuSelection) {
                default:
                case 0: state.mainMenuState = MainMenuState::GameStart; break;
                case 1: state.mainMenuState = MainMenuState::ExtraStart; break;
                case 2: state.mainMenuState = MainMenuState::StagePractice; break;
                case 3: state.mainMenuState = MainMenuState::Replays; break;
                case 4: state.mainMenuState = MainMenuState::PlayerData; break;
                case 5: state.mainMenuState = MainMenuState::MusicRoom; break;
                case 6: state.mainMenuState = MainMenuState::Options; break;
            }
        }
        else {
            state.mainMenuState = MainMenuState::TitleScreen;
        }
    }
    else {
        // In game and splash title screen
        state.gameState = GameState::Playing_CustomResources;
        state.stageState = StageState::Stage;

        // Note that ZUN's naming for the BGM file names is not very consistent
        switch (bgm) {
            // Splash title screen
            case 0:
                state.mainMenuState = MainMenuState::TitleScreen;
                state.gameState = GameState::MainMenu;
                break;

            // Ending
            case 18:
                state.gameState = GameState::Ending;
                break;

            // Staff roll
            case 19:
                state.gameState = GameState::StaffRoll;
                break;

            // The rest should be in-game
            default:
                break;
        }
    }
  
    // Check if the game over music is playing.
    if (bgm_playing == "th10_17.wav") {
        state.gameState = GameState::GameOver;
    }

    const TouhouAddress enemyStatePtr = ReadProcessMemoryInt(processHandle, ENEMY_STATE); // Get enemy state address
    if (state.gameState == GameState::Playing_CustomResources && (enemyStatePtr != 0)) {
        const int fightingBoss = ReadProcessMemoryInt(processHandle, (enemyStatePtr + 0x131C));

        // NOLINTBEGIN(bugprone-branch-clone)
        if (fightingBoss == 3) {
            // Stage 1: Kisume
            if ((stage == 1 && (gameState >= 6 && gameState <= 8)) || gameState == 15) {
                state.stageState = StageState::Midboss;
            }
            // Stage 1: Yamame
            else if (stage == 1 && (gameState == 2 || gameState >= 24)) {
                state.stageState = StageState::Boss;
            }

            // Stage 2: Parsee (mid-boss)
            else if (stage == 2 && (gameState == 6 || (gameState == 43 && gameStateFrames <= 2040))) {
                state.stageState = StageState::Midboss;
            }
            // Stage 2: Parsee (boss)
            else if (stage == 2 && (gameState == 2 || gameState >= 24)) {
                state.stageState = StageState::Boss;
            }

            // Stage 3: Yuugi (mid-boss)
            else if (stage == 3 && (gameState == 6 || gameState == 43 || gameState == 4)) {
                state.stageState = StageState::Midboss;
            }
            // Stage 3: Yuugi (boss)
            else if (stage == 3 && (gameState == 2 || gameState >= 24)) {
                state.stageState = StageState::Boss;
            }

            // Stage 4: Orin (start)
            else if (stage == 4 && (gameState == 6 && gameStateFrames <= 900)) {
                state.stageState = StageState::Midboss;
            }
            // Stage 4: Orin (mid-boss)
            else if (stage == 4 && (gameState == 7 && gameStateFrames <= 1590)) {
                state.stageState = StageState::Midboss;
            }
            // Stage 4: Satori (boss)
            else if (stage == 4 && (gameState == 2 || gameState >= 24)) {
                state.stageState = StageState::Boss;
            }

            // Stage 5: Orin (mid-boss)
            else if (stage == 5 && (gameState == 6 || (gameState == 7 && gameStateFrames <= 1200) || gameState == 15)) {
                state.stageState = StageState::Midboss;
            }
            // Stage 5: Orin (boss)
            else if (stage == 5 && (gameState == 2 || gameState >= 24)) {
                state.stageState = StageState::Boss;
            }

            // Stage 6: Orin (mid-boss)
            else if (stage == 6 && (gameState == 6 || (gameState == 15 && gameStateFrames <= 2220))) {
                state.stageState = StageState::Midboss;
            }
            // Stage 6: Utsuho (boss)
            else if (stage == 6 && gameState >= 24) {
                state.stageState = StageState::Boss;
            }

            // Stage 7 (Extra): Sanae
            else if (stage == 7 && (gameState == 6 || (gameState == 0 && (stageFrames > gameStateFrames) && gameStateFrames <= 11200))) {
                state.stageState = StageState::Midboss;
            }
            // Stage 7 (Extra): Koishi
            else if (stage == 7 && (gameState == 2 || gameState >= 24)) {
                state.stageState = StageState::Boss;
            }
        }
        // NOLINTEND(bugprone-branch-clone)
    }

    // Read current game progress
    state.lives = ReadProcessMemoryInt(processHandle, LIVES);

    // The game stores power value increments as integer, but is displayed as float. 1 increment = 0.05 power.
    const int integerPower = ReadProcessMemoryInt(processHandle, POWER);
    power = static_cast<float>(integerPower) / 20.0F;

    state.score = ReadProcessMemoryInt(processHandle, SCORE);
    state.gameOvers = ReadProcessMemoryInt(processHandle, GAMEOVERS);

    if (state.gameState == GameState::Playing_CustomResources) {
        const int practiceFlag = ReadProcessMemoryInt(processHandle, PRACTICE_FLAG);
        const int replayFlag = ReadProcessMemoryInt(processHandle, REPLAY_FLAG);

        if (practiceFlag == 16) {
            state.gameState = GameState::StagePractice;
        }
        else if (replayFlag == 2) {
            state.gameState = GameState::WatchingReplay;
        }
    }
}

std::string Touhou11::getMidbossName() const {
    switch (stage) {
        case 1: return "Kisume";
        case 2: return "Parsee Mizuhashi";
        case 3: return "Yuugi Hoshiguma";
        case 4:
        case 5:
        case 6: return "Rin Kaenbyou";
        case 7: return "Sanae Kochiya";
        default: return "";
    }
}

std::string Touhou11::getBossName() const {
    switch (stage) {
        case 1: return "Yamame Kurodani";
        case 2: return "Parsee Mizuhashi";
        case 3: return "Yuugi Hoshiguma";
        case 4: return "Satori Komeiji";
        case 5: return "Rin Kaenbyou";
        case 6: return "Utsuho Reiuji";
        case 7: return "Koishi Komeiji";
        default: return "";
    }
}

std::string Touhou11::getBGMName() const {
    return th11_musicNames.at(bgm);
}

// Display power instead of bombs
std::string Touhou11::getCustomResources() const {
    std::string resources = std::to_string(state.lives);
    resources.append("/");
    std::string powerStr = std::to_string(power);
    powerStr.resize(4); // ez way to format to 2 d.p.
    resources.append(powerStr);

    return resources;
}
