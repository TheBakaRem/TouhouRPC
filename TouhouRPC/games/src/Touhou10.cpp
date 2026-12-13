#include "Touhou10.hpp"

#include <regex>
#include <string>

#include "Enums.hpp"
#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"

Touhou10::Touhou10(PROCESSENTRY32W const& pe32) : TouhouBase(pe32) {}

void Touhou10::readDataFromGameProcess() {
    // The BGM playing will be used to determine a lot of things
    std::string const bgm_playing = ReadProcessMemoryString(processHandle, BGM_STR_1, 20);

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
        case 0: state.subCharacter = SubCharacter::A; break;
        case 1: state.subCharacter = SubCharacter::B; break;
        case 2: state.subCharacter = SubCharacter::C; break;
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
            case 2:
                state.mainMenuState = MainMenuState::TitleScreen;
                state.gameState = GameState::MainMenu;
                break;
            
            // Ending
            case 13:
                state.gameState = GameState::Ending;
                break;

            // Staff roll
            case 14:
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

    if (state.gameState == GameState::Playing_CustomResources) {
        // All non-(mid)boss states are below 6, e.g. 1 or 3 for conversations, 2 for post-boss
        if (gameState >= 24) {
            // States 24-31, 43-52 are boss only
            state.stageState = StageState::Boss;
        }
        else if (gameState >= 6) {
            // States 6 and 15 are midboss only
            // On all stages except 2 and 4, the gameState reverts to 0 after mid-boss disappears
            if (stage == 2 || stage == 4) {
                if (gameStateFrames < 900) { // same for both
                    state.stageState = StageState::Midboss;
                }
            }
            else {
                state.stageState = StageState::Midboss;
            }
        }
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

std::string Touhou10::getMidbossName() const {
    switch (stage) {
        case 1: return "Shizuha Aki";
        case 2: return "Hina Kagiyama";
        case 3: return "Nitori Kawashiro";
        case 4: return "Momiji Inubashiri";
        case 5: return "Sanae Kochiya";
        // case 6: none
        case 7: return "Kanako Yasaka";
        default: return "";
    }
}

std::string Touhou10::getBossName() const {
    switch (stage) {
        case 1: return "Minoriko Aki";
        case 2: return "Hina Kagiyama";
        case 3: return "Nitori Kawashiro";
        case 4: return "Aya Shameimaru";
        case 5: return "Sanae Kochiya";
        case 6: return "Kanako Yasaka";
        case 7: return "Suwako Moriya";
        default: return "";
    }
}

std::string Touhou10::getBGMName() const {
    return th10_musicNames.at(bgm);
}

// Display power instead of bombs
std::string Touhou10::getCustomResources() const {
    std::string resources = std::to_string(state.lives);
    resources.append("/");
    std::string powerStr = std::to_string(power);
    powerStr.resize(4); // ez way to format to 2 d.p.
    resources.append(powerStr);

    return resources;
}
