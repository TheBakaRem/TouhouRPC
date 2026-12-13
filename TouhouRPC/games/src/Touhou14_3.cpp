#include "Touhou14_3.hpp"

#include <string>

#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"

Touhou14_3::Touhou14_3(PROCESSENTRY32W const& pe32) : TouhouBase(pe32) {}

void Touhou14_3::readDataFromGameProcess() {
    // MENUS
    const TouhouAddress menuDataPtr = ReadProcessMemoryInt(processHandle, MENU_DATA_PTR); // Pointer to the data available in the menu (stage completion, scenes completed, etc.)

    // Check for sub item lock as soon as possible
    if (menuDataPtr != 0) {
        subItemLock = ReadProcessMemoryInt(processHandle, (menuDataPtr + MENU_DATA_SUB_ITEM_LOCK_OFFSET));
    }
    const TouhouAddress inMenuPtr = ReadProcessMemoryInt(processHandle, IN_MENU_PTR); // Pointer to menu data, most notably which menu is currently open. If nullptr, we're in game, else we're in the menus.

    if (inMenuPtr == 0) {
        // In game
        state.gameState = GameState::Playing_CustomResources;
        state.stageState = StageState::Stage;
        state.character = Character::Seija;
        state.difficulty = Difficulty::NoDifficultySettings;
    }
    else {
        // In the main menu
        state.gameState = GameState::MainMenu;
        menuState = ReadProcessMemoryInt(processHandle, (inMenuPtr + IN_MENU_STATUS_OFFSET));
        switch (menuState) {
            // Main menu
            default:
            case 1:
                state.mainMenuState = MainMenuState::TitleScreen;
                break;
            
            // Options
            case 3:
            case 4:
                state.mainMenuState = MainMenuState::Options;
                break;

            // Manual
            case 5:
                state.mainMenuState = MainMenuState::Manual;
                break;

            // Music room
            case 6:
                state.mainMenuState = MainMenuState::MusicRoom;
                bgm_playing = ReadProcessMemoryString(processHandle, MUSIC_FILE_PLAYED, 20);
                break;

            // Replay select
            case 7:
                state.gameState = GameState::MainMenu;
                state.mainMenuState = MainMenuState::Replays;
                break;

            // Scene select
            case 11:
                state.gameState = GameState::MainMenu;
                state.mainMenuState = MainMenuState::GameStart_Custom;
                break;

            // Nicknames list (achievements page)
            case 12:
                state.gameState = GameState::MainMenu;
                state.mainMenuState = MainMenuState::Achievements;
                break;
        }
    }

    // Custom menu display
    if (state.gameState == GameState::MainMenu && state.mainMenuState == MainMenuState::GameStart_Custom && menuDataPtr != 0) {
        // Setting total score and completed scenes
        // TODO: Total score count
        completedScenes = ReadProcessMemoryInt(processHandle, (menuDataPtr + MENU_DATA_NB_SCENES_COMPLETED_OFFSET));
    }

    // IN-GAME
    if (state.gameState == GameState::Playing_CustomResources) {
        // Read current game progress
        const int playerState = ReadProcessMemoryInt(processHandle, LIFE_COUNT);
        const int pauseType = ReadProcessMemoryInt(processHandle, PAUSE);

        state.score = ReadProcessMemoryInt(processHandle, CURRENT_SCORE);
        stage = ReadProcessMemoryInt(processHandle, CURRENT_STAGE);
        stageFrames = ReadProcessMemoryInt(processHandle, CURRENT_TIMER);

        const TouhouAddress itemDataPtr = ReadProcessMemoryInt(processHandle, ITEM_DATA_PTR); // Item data pointer (number of uses on items).
        if (itemDataPtr != 0) {
            currMainItem = ReadProcessMemoryInt(processHandle, MAIN_ITEM);
            state.mainItemUses = ReadProcessMemoryInt(processHandle, (itemDataPtr + ITEM_DATA_MAIN_NB_USES_OFFSET));
    
            currSubItem = ReadProcessMemoryInt(processHandle, SUB_ITEM);
            state.subItemUses = ReadProcessMemoryInt(processHandle, (itemDataPtr + ITEM_DATA_SUB_NB_USES_OFFSET));
        }

        // Check player death
        if (playerState == -1 && pauseType == PauseType::WIN_LOSE) {
            state.gameState = GameState::Fail;
        }

        // Check player completion (item and no-item clear)
        if (playerState == 0 && pauseType == PauseType::WIN_LOSE) {
            state.gameState = GameState::Completed;
        }

        // Read game mode (done in last, so we can overwrite other game states in case we're in a replay)
        gameMode = static_cast<GameMode>(ReadProcessMemoryInt(processHandle, GAME_MODE));
        switch (gameMode) {
            case GameMode::GAME_MODE_STANDARD: break; // could be main menu or playing, no need to overwrite anything
            case GameMode::GAME_MODE_REPLAY: state.gameState = GameState::WatchingReplay; break;
            default: break; // Do not handle other game mode types.
        }
    }
}

// Custom mission select resources
std::string Touhou14_3::getCustomMenuResources() const {
    // Resource std::string
    std::string resources = std::to_string(completedScenes);
    resources.append(" completed scenes");
    // TODO: Can add the number of nicknames earned here.
    return resources;

}

// Change how the Playing_CustomResources is handled for this game.
void Touhou14_3::setGameDetailsInfo(std::string& details) const {
    if (state.gameState != GameState::Playing_CustomResources) {
        // We just want to change how Playing_CustomResources is handled.
        // The rest is unchanged.
        TouhouBase::setGameDetailsInfo(details);
        return;
    }

    // We show the stage number (day-scene) and it's name
    details.clear();
    if (stage >= 1 && stage <= 75) {
        details.append(getStageName());

        details.append(": ");
        details.append(th143_stageNames.at(stage));
    }
}

// Change how the Playing_CustomResources is handled for this game.
void Touhou14_3::setGameStateInfo(std::string& info) const {
    if (state.gameState != GameState::Playing_CustomResources) {
        // We just want to change how Playing_CustomResources is handled.
        // The rest is unchanged.
        TouhouBase::setGameStateInfo(info);
        return;
    }

    info.clear();
    info.append("Fighting ");
    info.append(th143_bossAndSpells.at(stage));
}

void Touhou14_3::setLargeImageInfo(std::string& icon, std::string& text) const {
    icon.clear(), text.clear();

    // In the scene selection menu (we show Seija's image here since she's not shown anywhere else)
    if (state.mainMenuState == MainMenuState::GameStart_Custom) {
        icon.append("seija");
        text.append("Seija");
        return;
    }

    // In-menu check
    if (shouldShowCoverIcon()) {
        icon.append("cover");
        return;
    }

    // In-game
    text.append("Main: ");
    switch (currMainItem) {
        default:
        case Items::FABRIC:
            icon.append("fabric");
            text.append("Nimble Fabric");
            break;
        case Items::CAMERA:
            icon.append("camera");
            text.append("Tengu's Toy Camera");
            break;
        case Items::UMBRELLA:
            icon.append("umbrella");
            text.append("Gap-Folding Umbrella");
            break;
        case Items::LANTERN:
            icon.append("lantern");
            text.append("Ghastly Send-Off Lantern");
            break;
        case Items::YIN_YANG_ORB:
            icon.append("yinyang");
            text.append("Bloodthirsty Yin-Yang Orb");
            break;
        case Items::BOMB:
            icon.append("bomb");
            text.append("Four-Foot Magic Bomb");
            break;
        case Items::JIZO:
            icon.append("jizo");
            text.append("Substitute Jizo");
            break;
        case Items::DOLL:
            icon.append("doll");
            text.append("Cursed Decoy Doll");
            break;
        case Items::MALLET:
            icon.append("mallet");
            text.append("Miracle Mallet (Replica)");
            break;
    }

    text.append(" - ");
    text.append(std::to_string(state.mainItemUses));
    text.append(" uses left.");
}

void Touhou14_3::setSmallImageInfo(std::string& icon, std::string& text) const {
    icon.clear(), text.clear();

    // In-menu check
    if (shouldShowCoverIcon()) { return; }

    // In-game (only if we're in stage 6-1 or if said stage has been completed at least once)
    if (stage == 35 || subItemLock > 0) {
        bool hasUses = false;

        text.append("Sub: ");
        switch (currSubItem) {
            default:
            case Items::FABRIC:
                icon.append("fabric");
                text.append("Nimble Fabric");
                hasUses = true;
                break;
            case Items::CAMERA:
                icon.append("camera");
                text.append("Tengu's Toy Camera");
                break;
            case Items::UMBRELLA:
                icon.append("umbrella");
                text.append("Gap-Folding Umbrella");
                hasUses = true;
                break;
            case Items::LANTERN:
                icon.append("lantern");
                text.append("Ghastly Send-Off Lantern");
                break;
            case Items::YIN_YANG_ORB:
                icon.append("yinyang");
                text.append("Bloodthirsty Yin-Yang Orb");
                break;
            case Items::BOMB:
                icon.append("bomb");
                text.append("Four-Foot Magic Bomb");
                break;
            case Items::JIZO:
                icon.append("jizo");
                text.append("Substitute Jizo");
                hasUses = true;
                break;
            case Items::DOLL:
                icon.append("doll");
                text.append("Cursed Decoy Doll");
                break;
            case Items::MALLET:
                icon.append("mallet");
                text.append("Miracle Mallet (Replica)");
                break;
        }

        if (hasUses) {
            text.append(" - ");
            text.append(std::to_string(state.subItemUses));
            text.append(" uses left.");
        }
    }
}

// Custom stage name, because the game operates with a day-scene style.
std::string Touhou14_3::getStageName() const {
    if (stage > 0 && stage <= 75) {
        int day = 0;
        int scene = 0;

        // Bruteforce to get day-scene values
        if      (stage >= 1  && stage <= 6 ) { day = 1;  scene = stage; }
        else if (stage >= 7  && stage <= 12) { day = 2;  scene = stage - 6; }
        else if (stage >= 13 && stage <= 19) { day = 3;  scene = stage - 12; }
        else if (stage >= 20 && stage <= 26) { day = 4;  scene = stage - 19; }
        else if (stage >= 27 && stage <= 34) { day = 5;  scene = stage - 26; }
        else if (stage >= 35 && stage <= 42) { day = 6;  scene = stage - 34; }
        else if (stage >= 43 && stage <= 50) { day = 7;  scene = stage - 42; }
        else if (stage >= 51 && stage <= 57) { day = 8;  scene = stage - 50; }
        else if (stage >= 58 && stage <= 65) { day = 9;  scene = stage - 57; }
        else if (stage >= 66 && stage <= 75) { day = 10; scene = stage - 65; }

        std::string name = "Stage ";
        name.append(std::to_string(day)); name.append("-"); name.append(std::to_string(scene));
        return name;
    }

    return "";
}

// Music name
std::string Touhou14_3::getBGMName() const {
    std::string fileName = bgm_playing;
    
    // Remove the "bgm/" part if it exists
    if (bgm_playing.at(0) == 'b') {
        fileName = fileName.substr(4);
    }

    if (fileName.starts_with("th143_01")) { return th143_musicNames.at(0); }
    if (fileName.starts_with("th143_02")) { return th143_musicNames.at(1); }
    if (fileName.starts_with("th143_05")) { return th143_musicNames.at(2); }
    if (fileName.starts_with("th143_06")) { return th143_musicNames.at(3); }
    if (fileName.starts_with("th143_07")) { return th143_musicNames.at(4); }
    if (fileName.starts_with("th14_03"))  { return th143_musicNames.at(5); }
    if (fileName.starts_with("th14_12"))  { return th143_musicNames.at(6); }
    if (fileName.starts_with("th14_10"))  { return th143_musicNames.at(7); }
    if (fileName.starts_with("th125_06")) { return th143_musicNames.at(8); }
    return notSupported; // In case an error occurs
}
