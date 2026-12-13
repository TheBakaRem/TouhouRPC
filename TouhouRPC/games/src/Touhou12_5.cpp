#include "Touhou12_5.hpp"

#include <cstddef>
#include <string>
#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"

Touhou12_5::Touhou12_5(PROCESSENTRY32W const& pe32) : TouhouBase(pe32) {}

void Touhou12_5::readDataFromGameProcess() {
    // MENUS
    const TouhouAddress menuDataPtr = ReadProcessMemoryInt(processHandle, MENU_DATA_PTR);
    const TouhouAddress mainMenuStatePtr = ReadProcessMemoryInt(processHandle, MENU_STATE_PTR);

    // CHARACTER
    player = ReadProcessMemoryInt(processHandle, PLAYER_SELECT);

    // MUSIC PLAYING
    bgm_playing = ReadProcessMemoryString(processHandle, BGM_STR, 20);

    if (mainMenuStatePtr != 0) {
        // In the main menu
        state.gameState = GameState::MainMenu;
        menuState = ReadProcessMemoryInt(processHandle, (mainMenuStatePtr + MENU_STATE_OFFSET));
        switch (menuState) {
            default:
            case MainMenuStateValues::MAIN_MENU:
                state.mainMenuState = MainMenuState::TitleScreen;
                break;
            case MainMenuStateValues::MISSION_SELECT:
                state.mainMenuState = MainMenuState::GameStart_Custom;
                state.character = (player == 0 ? Character::Aya : Character::Hatate);
                lastSelectionValue = MainMenuStateValues::MISSION_SELECT;
                break;
            case MainMenuStateValues::REPLAY_SELECT:
                state.mainMenuState = MainMenuState::Replays;
                lastSelectionValue = MainMenuStateValues::REPLAY_SELECT;
                break;
            case MainMenuStateValues::OPTIONS:
                state.mainMenuState = MainMenuState::Options;
                break;
            case MainMenuStateValues::MUSIC_ROOM:
                state.mainMenuState = MainMenuState::MusicRoom;
                break;
            case MainMenuStateValues::MANUAL:
                state.mainMenuState = MainMenuState::Manual;
                break;
        }
    }
    else {
        // In game
        if (bgm_playing.at(0) == 'b') {
            // If menu pointer is nullptr and the music starts with "b", we know we are on the demo replays, so we stay on the main menu state
            state.gameState = GameState::MainMenu;
            state.mainMenuState = MainMenuState::TitleScreen;
        }
        else if (lastSelectionValue == MainMenuStateValues::REPLAY_SELECT) {
            // We are in a replay if the last valid selection value was replay select
            state.gameState = GameState::WatchingReplay;
        }
        else {
            // We are in-game otherwise
            state.gameState = GameState::Playing_CustomResources;
        }
        
        state.character = (player == 0 ? Character::Aya : Character::Hatate);
        state.difficulty = Difficulty::NoDifficultySettings;
        state.stageState = StageState::Stage;
    }

    // Custom menu display
    if (state.gameState == GameState::MainMenu && state.mainMenuState == MainMenuState::GameStart_Custom && menuDataPtr != 0) {
        // Setting total score and completed scenes
        combinedPhotoScoreAya = 0;
        completedScenesAya = 0;

        combinedPhotoScoreHatate = 0;
        completedScenesHatate = 0;

        for (size_t i = 0; i < 139; i++) { // Iterating over all scores for Aya
            const int levelScore = ReadProcessMemoryInt(processHandle, (menuDataPtr + MENU_DATA_FIRST_SCORE_OFFSET_AYA + (MENU_DATA_NEXT_SCORE_OFFSET_ADD * i)));
            if (levelScore > 0) {
                completedScenesAya++;
                combinedPhotoScoreAya += levelScore;
            }
        }

        for (size_t i = 0; i < 129; i++) { // Iterating over all scores for Hatate
            const int levelScore = ReadProcessMemoryInt(processHandle, (menuDataPtr + MENU_DATA_FIRST_SCORE_OFFSET_HATATE + (MENU_DATA_NEXT_SCORE_OFFSET_ADD * i)));
            if (levelScore > 0) {
                completedScenesHatate++;
                combinedPhotoScoreHatate += levelScore;
            }
        }
    }

    // In-game display
    if (state.gameState == GameState::Playing_CustomResources) {
        // Read current game progress
        const int playerState = ReadProcessMemoryInt(processHandle, GAME_DATA_PLAYER_STATE, 1);
        state.score = ReadProcessMemoryInt(processHandle, GAME_DATA_SCORE);
        stage = ReadProcessMemoryInt(processHandle, GAME_DATA_STAGE);
        stageFrames = ReadProcessMemoryInt(processHandle, GAME_DATA_TIMER);

        const TouhouAddress photoDataPtr = ReadProcessMemoryInt(processHandle, GAME_PHOTO_STATS_PTR);
        if (photoDataPtr != 0) {
            state.currentPhotoCount = ReadProcessMemoryInt(processHandle, (photoDataPtr + GAME_PHOTO_STATS_CURR_PHOTOS_OFFSET));
            state.requiredPhotoCount = ReadProcessMemoryInt(processHandle, (photoDataPtr + GAME_PHOTO_STATS_REQUIRED_PHOTOS_OFFSET));
        }

        // Check player death
        if (playerState == PauseType::WIN_LOSE_TUTORIAL && state.currentPhotoCount < state.requiredPhotoCount) {
            state.gameState = GameState::Fail;
        }

        // Check player completion
        if (playerState == PauseType::WIN_LOSE_TUTORIAL && state.currentPhotoCount == state.requiredPhotoCount) {
            state.gameState = GameState::Completed;
        }
    }
}

// Custom mission select resources
std::string Touhou12_5::getCustomMenuResources() const {
    // Formatted score
    const std::string scoreString = formatScore(state.character == Character::Aya ? combinedPhotoScoreAya : combinedPhotoScoreHatate);

    // Resource std::string
    std::string resources = std::to_string(state.character == Character::Aya ? completedScenesAya : completedScenesHatate);
    resources.append(" completed scenes / ");

    resources.append(scoreString);
    resources.append(" combined photo score");
    return resources;
}

// Custom in-game resources (photo n° display)
std::string Touhou12_5::getCustomResources() const {
    std::string resources = "Photo No ";
    resources.append(std::to_string(state.currentPhotoCount));
    resources.append("/");
    resources.append(std::to_string(state.requiredPhotoCount));
    return resources;
}

void Touhou12_5::setGameStateInfo(std::string& info) const {
    if (state.gameState != GameState::Playing_CustomResources) {
        // We just want to change how Playing_CustomResources is handled.
        // The rest is unchanged.
        TouhouBase::setGameStateInfo(info);
        return;
    }
    
    info.clear();
    info.append("Fighting ");
    info.append(th125_bossAndSpells.at(stage));
}

void Touhou12_5::setLargeImageInfo(std::string& icon, std::string& text) const {
    if (state.mainMenuState != MainMenuState::GameStart_Custom) {
        // We just want to change how GameStart_Custom (scene selection) is handled.
        // The rest is unchanged.
        TouhouBase::setLargeImageInfo(icon, text);
        return;
    }
    
    icon.clear(), text.clear();
    icon.append(state.character == Character::Aya ? "aya" : "hatate");
    text.append(state.character == Character::Aya ? "Aya" : "Hatate");
}

// Custom stage name, because the game operates with a level-scene style.
std::string Touhou12_5::getStageName() const {
    if (stage >= 0 && stage < 140) {
        const int level = (stage / 10) + 1;
        const int scene = (stage % 10) + 1;

        if (level < 13) {
            // Standard level
            std::string name = "Level ";
            name.append(std::to_string(level));
            name.append("-");
            name.append(std::to_string(scene));
            return name;
        }
        if (level == 13) {
            // Extra level
            std::string name = "Level EX-";
            name.append(std::to_string(scene));
            return name;
        }
        if (level > 13) {
            // Aya special levels
            std::string name = "Level \?\?-";
            name.append(std::to_string(scene));
            return name;
        }
    }

    // Unknown stage
    return "";
}

std::string Touhou12_5::getBGMName() const {
    const std::string fileName = bgm_playing;
    if (fileName.starts_with("bgm/th125_00")) { return th125_musicNames.at(0); }
    if (fileName.starts_with("bgm/th125_01")) { return th125_musicNames.at(1); }
    if (fileName.starts_with("bgm/th125_03")) { return th125_musicNames.at(2); }
    if (fileName.starts_with("bgm/th125_04")) { return th125_musicNames.at(3); }
    if (fileName.starts_with("bgm/th125_05")) { return th125_musicNames.at(4); }
    if (fileName.starts_with("bgm/th125_06")) { return th125_musicNames.at(5); }
    return notSupported; // In case an error occurs
}

std::string Touhou12_5::createFormattedScore() const {
    // Score is properly calculated by the game, which is not the norm
    return formatScore(state.score);
}
