#include "Touhou09_5.hpp"

#include <string>

#include "Enums.hpp"
#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"

Touhou09_5::Touhou09_5(PROCESSENTRY32W const& pe32) : TouhouBase(pe32) {}

void Touhou09_5::readDataFromGameProcess() {
    // MENUS
    menuState = ReadProcessMemoryInt(processHandle, IN_MENU, 1);
    const TouhouAddress gameDataPtr = ReadProcessMemoryInt(processHandle, GAME_DATA_PTR);
    const TouhouAddress menuDataPtr = ReadProcessMemoryInt(processHandle, MENU_DATA_PTR);
    const TouhouAddress othermainMenuStatePtr = ReadProcessMemoryInt(processHandle, OTHER_MENU_STATE_PTR);

    switch (menuState) {
        default:
        case 1:
            if (gameDataPtr == 0) {
                // Game data pointer == 0, means we are in the main menu
                // When in the main menu, othermainMenuStatePtr isn't nullptr, so we can use it here.
                const int otherMainMenuStateValue = ReadProcessMemoryInt(processHandle, othermainMenuStatePtr + OTHER_MENU_STATE_OFFSET);;

                // Check which type of main menu we're in
                switch (otherMainMenuStateValue) {
                    default:
                    case OtherMainMenuStateValues::MAIN_MENU:
                        state.gameState = GameState::MainMenu;
                        state.mainMenuState = MainMenuState::TitleScreen;
                        break;
                    case OtherMainMenuStateValues::OPTIONS:
                        state.gameState = GameState::MainMenu;
                        state.mainMenuState = MainMenuState::Options;
                        break;
                    case OtherMainMenuStateValues::MUSIC_ROOM:
                        state.gameState = GameState::MainMenu;
                        state.mainMenuState = MainMenuState::MusicRoom;
                        bgm_playing = ReadProcessMemoryString(processHandle, BGM_STR, 20);
                        break;
                    case OtherMainMenuStateValues::MANUAL:
                        state.gameState = GameState::MainMenu;
                        state.mainMenuState = MainMenuState::Manual;
                        break;
                }
                // Mission select and replay select are not checked here, as they are already detected by mainMenuState
            }
            else {
                // Game data pointer != 0, means we are in game
                state.gameState = GameState::Playing_CustomResources;
                state.stageState = StageState::Stage;
                state.character = Character::Aya;
                state.difficulty = Difficulty::NoDifficultySettings;
            }
            break;
        case 2:
            // We are in a replay
            state.gameState = GameState::WatchingReplay;
            state.character = Character::Aya;
            state.difficulty = Difficulty::NoDifficultySettings;
            break;
        case 5:
            // We are selecting a scene
            state.gameState = GameState::MainMenu;
            state.mainMenuState = MainMenuState::GameStart_Custom;
            break;
        case 21:
            // We are selecting a replay
            state.gameState = GameState::MainMenu;
            state.mainMenuState = MainMenuState::Replays;
            break;
    }

    // Custom menu display
    if ((state.gameState == GameState::MainMenu && state.mainMenuState == MainMenuState::GameStart_Custom) && (menuDataPtr != 0)) {
        // Setting total score and completed scenes
        combinedPhotoScore = 0;
        completedScenes = 0;

        for (int i = 0; i < 108; i++) {
            // Iterating over all level scores
            // TODO: Test score calculation, I think it's broken right now (doesn't use MENU_DATA_NEXT_SCORE_OFFSET_ADD).
            const int levelScore = ReadProcessMemoryInt(processHandle, menuDataPtr + MENU_DATA_FIRST_SCORE_OFFSET);
            if (levelScore > 0) {
                completedScenes++;
                combinedPhotoScore += levelScore;
            }
        }
    }
    

    // IN-GAME
    if (state.gameState == GameState::Playing_CustomResources) {
        // Read current game progress
        const unsigned int playerState = ReadProcessMemoryInt(processHandle, gameDataPtr + GAME_DATA_PLAYER_STATE_OFFSET, 1);
        state.score = ReadProcessMemoryInt(processHandle, gameDataPtr + GAME_DATA_SCORE_OFFSET);
        stage = ReadProcessMemoryInt(processHandle, gameDataPtr + GAME_DATA_STAGE_OFFSET);
        stageFrames = ReadProcessMemoryInt(processHandle, gameDataPtr + GAME_DATA_TIMER_OFFSET);

        const TouhouAddress photoDataPtr = ReadProcessMemoryInt(processHandle, gameDataPtr + GAME_PHOTO_STATS_PTR_OFFSET);
        if (photoDataPtr != 0) {
            state.currentPhotoCount = ReadProcessMemoryInt(processHandle, photoDataPtr + GAME_PHOTO_STATS_CURR_PHOTOS_OFFSET);
            state.requiredPhotoCount = ReadProcessMemoryInt(processHandle, photoDataPtr + GAME_PHOTO_STATS_REQUIRED_PHOTOS_OFFSET);
        }

        // Check player death
        if ((playerState & GAME_DATA_PLAYER_STATE_DEATH_FLAG) != 0) {
            state.gameState = GameState::Fail;
        }

        // Check player completion
        if ((playerState & GAME_DATA_PLAYER_STATE_COMPLETE_FLAG) != 0) {
            state.score /= 10; // getFormattedScore multiplies the given score by 10.
            state.gameState = GameState::Completed;
        }
    }
}

// Custom mission select resources
std::string Touhou09_5::getCustomMenuResources() const {
    // Formatted score 
    const std::string scoreString = formatScore(combinedPhotoScore);

    // Resource std::string
    std::string resources = std::to_string(completedScenes);
    resources.append(" completed scenes / ");

    resources.append(scoreString);
    resources.append(" combined photo score");
    return resources;
}

// Custom in-game resources (photo n° display)
std::string Touhou09_5::getCustomResources() const {
    std::string resources = "Photo No ";
    resources.append(std::to_string(state.currentPhotoCount));
    resources.append("/");
    resources.append(std::to_string(state.requiredPhotoCount));
    return resources;
}

void Touhou09_5::setGameStateInfo(std::string& info) const {
    if (state.gameState != GameState::Playing_CustomResources) {
        // We just want to change how Playing_CustomResources is handled.
        // The rest is unchanged.
        TouhouBase::setGameStateInfo(info);
        return;
    }
    
    info.clear();
    info.append("Fighting ");
    info.append(th095_bossAndSpells.at(stage));
}

// Custom stage name, because the game operates with a level-scene style.
std::string Touhou09_5::getStageName() const {
    if (stage >= 0 && stage < 110) {
        const int level = (stage / 10) + 1;
        const int scene = (stage % 10) + 1;

        if (level < 11) {
            std::string name = "Level ";
            name.append(std::to_string(level));
            name.append("-");
            name.append(std::to_string(scene));
            return name;
        }
        std::string name = "Level EX-";
        name.append(std::to_string(scene));
        return name;
    }
    return "";
}

std::string Touhou09_5::getBGMName() const {
    if (bgm_playing.starts_with("th095_00") || bgm_playing.starts_with("th09_00")) {
        // When started by the main menu and not the music room, the filename is "th09_00.wav".
        return th095_musicNames.at(0);
    }
    if (bgm_playing.starts_with("th095_01")) {
        return th095_musicNames.at(1);
    }
    if (bgm_playing.starts_with("th095_02")) {
        return th095_musicNames.at(2);
    }
    if (bgm_playing.starts_with("th095_03")) {
        return th095_musicNames.at(3);
    }
    if (bgm_playing.starts_with("th095_04")) {
        return th095_musicNames.at(4);
    }
    if (bgm_playing.starts_with("th09_08_2")) {
        return th095_musicNames.at(5);
    }
    // In case an error occurs
    return notSupported; 
}
