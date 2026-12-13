#include "Touhou16.hpp"

#include <regex>
#include <string>

#include "Enums.hpp"
#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"

Touhou16::Touhou16(PROCESSENTRY32W const& pe32) : TouhouBase(pe32) {}

void Touhou16::readDataFromGameProcess() {
    // The BGM playing will be used to determine a lot of things
    const std::string bgm_playing = ReadProcessMemoryString(processHandle, BGM_STR, 20);

    // Get music number value "YY" from BGM string name "thXX_YY.wav"
    const std::regex reg(R"((bgm/)?th(\d+)_(\d+).wav)");
    // Game index value "XX"
    // Need to be checked due to the BGM "YY" value
    // overlapping between the game over (th128) and stage 4 themes (th16).
    int bgmGameIndex{ 0 };
    std::smatch matches;
    if (std::regex_search(bgm_playing, matches, reg)) {
        bgmGameIndex = std::stoi(matches.str(2));
        bgm = std::stoi(matches.str(3));
    }

    difficulty = ReadProcessMemoryInt(processHandle, DIFFICULTY);
    switch (difficulty) {
        default:
        case 0: state.difficulty = Difficulty::Easy; break;
        case 1: state.difficulty = Difficulty::Normal; break;
        case 2: state.difficulty = Difficulty::Hard; break;
        case 3: state.difficulty = Difficulty::Lunatic; break;
        case 4: state.difficulty = Difficulty::Extra; break;
    }

    // Read stage value
    stage = ReadProcessMemoryInt(processHandle, STAGE);

    const TouhouAddress menu_pointer = ReadProcessMemoryInt(processHandle, MENU_POINTER);
    if (menu_pointer != 0) {
        // The most reliable way of determining our current menu state is through the combination of
        // menu display state and extra flags that get set.
        // This is because of a bug detailed in Touhou14's source file

        /*
            display state (0x18) -> menu screen
            -----------------------------
             0 -> loading
             1 -> main menu
             5 -> game start
             5 -> extra start
             5 -> practice start
            17 -> spell card practice
            11 -> replay
            10 -> player data
            13 -> music room
             3 -> options
            16 -> all manual screens

            ---- sub sub menus ----
             6 -> char select
             7 -> subchar select
             8 -> practice stage select
            18 -> spell card select, N == num spells for stage
            19 -> spell card difficulty select
            20 -> spell card subtype select
            11 -> replay stage select
        */

        state.gameState = GameState::MainMenu;
        const int ds = ReadProcessMemoryInt(processHandle, (menu_pointer + 0x18));
        switch (ds) {
            default:
                state.mainMenuState = MainMenuState::TitleScreen;
                break;

            case 5:
            case 6:
            case 7:
            {
                // could be normal game, extra, or stage practice, we can check some extra stuff in order to find out.
                if (difficulty == 4) {
                    state.mainMenuState = MainMenuState::ExtraStart;
                }
                else {
                    const int practiceFlag = ReadProcessMemoryInt(processHandle, PRACTICE_SELECT_FLAG);
                    state.mainMenuState = (practiceFlag != 0) ? MainMenuState::StagePractice : MainMenuState::GameStart;
                }
                break;
            }

            case 8:
                state.mainMenuState = MainMenuState::StagePractice;
                break;

            case 17:
            case 18:
            case 19:
            case 20:
                state.mainMenuState = MainMenuState::SpellPractice;
                break;

            case 11:
                state.mainMenuState = MainMenuState::Replays;
                break;

            case 10:
                state.mainMenuState = MainMenuState::PlayerData;
                break;

            case 13:
                state.mainMenuState = MainMenuState::MusicRoom;
                break;

            case 3:
                state.mainMenuState = MainMenuState::Options;
                break;

            case 16:
                state.mainMenuState = MainMenuState::Manual;
                break;

        }
    }
    else {
        // In-game and splash title screen
        state.gameState = GameState::Playing;
        state.stageState = StageState::Stage;

        // Intentional fallthroughs to reduce code duplication
        // Note that ZUN's naming for the BGM file names is not very consistent
        switch (bgm) {
            // Splash title screen
            default:
            case 1:
                state.mainMenuState = MainMenuState::TitleScreen;
                state.gameState = GameState::MainMenu;
                break;
            
            // Stage 1
            case 3:
                state.stageState = StageState::Boss;
                [[fallthrough]];
            case 2:
                stage = 1;
                break;

            // Stage 2
            case 5:
                state.stageState = StageState::Boss;
                [[fallthrough]];
            case 4:
                stage = 2;
                break;

            // Stage 3
            case 7:
                state.stageState = StageState::Boss;
                [[fallthrough]];
            case 6:
                stage = 3;
                break;

            // Stage 4
            case 9:
                state.stageState = StageState::Boss;
                [[fallthrough]];
            case 8:
                // Check if BGM game index corresponds to Touhou 16 and not another game
                // This is due to the gameover theme having a game index of 128 and a value of 8, causing an overlap.
                if (bgmGameIndex == 16) {
                    stage = 4;
                }
                break;

            // Stage 5
            case 11:
                state.stageState = StageState::Boss;
                [[fallthrough]];
            case 10:
                stage = 5;
                break;

            // Stage 6
            case 12:
                state.stageState = StageState::Boss;
                [[fallthrough]];
            case 13:
                stage = 6;
                break;

            // Extra stage
            case 17:
                state.stageState = StageState::Boss;
                [[fallthrough]];
            case 16:
                stage = 7;
                break;

            // Ending
            case 14:
                state.gameState = GameState::Ending;
                break;

            // Staff roll
            case 15:
                state.gameState = GameState::StaffRoll;
                break;
        }
    }
    
    // Check if the game over music is playing.
    if (bgm_playing == "th128_08.wav") {
        state.gameState = GameState::GameOver;
    }

    // Enemy state object
    // This object holds various information about general ecl state.
    // Offset 0x1BC8 in this structure is used to indicate the main boss enemy
    // If it's 0 there is no main boss, if it's 4 it's a mid-boss or a boss

    // We know the main stage boss is triggered when music changes
    // So if the state isn't already defined, we check if the mid-boss is present
    if (state.gameState == GameState::Playing && state.stageState != StageState::Boss) {
        const TouhouAddress enemy_state_ptr = ReadProcessMemoryInt(processHandle, ENEMY_STATE_POINTER);
        if (enemy_state_ptr != 0) {
            const int boss_mode = ReadProcessMemoryInt(processHandle, (enemy_state_ptr + 0x1BC8));
            if (boss_mode == 4) {
                state.stageState = StageState::Midboss;
            }
            else {
                state.stageState = StageState::Stage;
            }
        }
    }

    // Read character info
    character = ReadProcessMemoryInt(processHandle, CHARACTER);
    switch (character) {
        default:
        case 0: state.character = Character::Reimu; break;
        case 1: state.character = Character::Cirno; break;
        case 2: state.character = Character::Aya; break;
        case 3: state.character = Character::Marisa; break;
    }

    const int subCharacter = ReadProcessMemoryInt(processHandle, SUB_CHARACTER);
    switch (subCharacter) {
        default:
        case 0: state.subCharacter = SubCharacter::Spring; break;
        case 1: state.subCharacter = SubCharacter::Summer; break;
        case 2: state.subCharacter = SubCharacter::Fall; break;
        case 3: state.subCharacter = SubCharacter::Winter; break;
    }

    // Read current game progress
    state.lives = ReadProcessMemoryInt(processHandle, LIVES);
    state.bombs = ReadProcessMemoryInt(processHandle, BOMBS);
    state.score = ReadProcessMemoryInt(processHandle, SCORE);
    state.gameOvers = ReadProcessMemoryInt(processHandle, GAMEOVERS);

    // Read Spell Card ID (for Spell Practice)
    spellCardID = ReadProcessMemoryInt(processHandle, SPELL_CARD_ID);

    // Read game mode
    gameMode = static_cast<GameMode>(ReadProcessMemoryInt(processHandle, GAME_MODE));
    switch (gameMode) {
        case GameMode::GAME_MODE_STANDARD: break; // could be main menu or playing, no need to overwrite anything
        case GameMode::GAME_MODE_REPLAY: state.gameState = GameState::WatchingReplay; break;
        case GameMode::GAME_MODE_CLEAR: state.gameState = GameState::StaffRoll; break;
        case GameMode::GAME_MODE_PRACTICE: state.gameState = GameState::StagePractice; break;
        case GameMode::GAME_MODE_SPELLPRACTICE: state.gameState = GameState::SpellPractice; break;
    }
}

std::string Touhou16::getMidbossName() const {
    switch (stage) {
        case 1: return "Eternity Larva";
        case 2: return "Nemuno Sakata";
        case 3: return "Lily White";
        case 4: return "Mai Teireida";
        case 5: return "Satono Nishida";
            // case 6: none
        case 7: return "Mai Teireida & Satono Nishida";
        default: return "";
    }
}

std::string Touhou16::getBossName() const {
    switch (stage) {
        case 1: return "Eternity Larva";
        case 2: return "Nemuno Sakata";
        case 3: return "Aunn Komano";
        case 4: return "Narumi Yatadera";
        case 5: return "Mai Teireida & Satono Nishida";
        case 6:
        case 7: return "Okina Matara";
        default: return "";
    }
}

std::string Touhou16::getSpellCardName() const {
    return th16_spellCardName.at(spellCardID);
}

std::string Touhou16::getBGMName() const {
    // No need to check for the BGM game index here as the music room only lists th16 themes.
    return th16_musicNames.at(bgm);
}
