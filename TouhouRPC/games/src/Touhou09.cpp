#include "Touhou09.hpp"

#include <string>

#include "Enums.hpp"
#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"


Touhou09::Touhou09(PROCESSENTRY32W const& pe32) : TouhouBase(pe32) {}

void Touhou09::readDataFromGameProcess() {
    // MENUS
    menuState = ReadProcessMemoryInt(processHandle, MENU_MODE, 1);
    const int inMenu = ReadProcessMemoryInt(processHandle, IN_MENU, 1);
    if (inMenu == 0 || inMenu == 14) {
        // In the main menu
        state.gameState = GameState::MainMenu;
        switch (menuState) {
            default:
            case 176:
                state.mainMenuState = MainMenuState::TitleScreen;
                break;
            case 196:
            case 180:
                state.mainMenuState = MainMenuState::GameStart;
                break;
            case 40:
                state.mainMenuState = MainMenuState::Replays;
                break;
            case 164:
            {
                state.mainMenuState = MainMenuState::MusicRoom;
                const TouhouAddress musicRoomPtr = ReadProcessMemoryInt(processHandle, MUSIC_ROOM_POINTER);
                if (musicRoomPtr != 0) {
                    bgm = ReadProcessMemoryInt(processHandle, (musicRoomPtr + MUSIC_ROOM_SELECTION_OFFSET));
                }
                break;
            }
        }
    }
    else {
        // In-game
        switch (menuState) {
            // Versus mode
            case 180:
            {
                state.gameState = GameState::Playing;
                state.stageState = StageState::Stage;
                const int matchMode = ReadProcessMemoryInt(processHandle, MATCH_MODE_MODE);
                gameMode = matchMode == 2 ? GameModePoFV::MatchAsP2 : GameModePoFV::Match;
                break;
            }

            // Watching a replay
            case 40:
                state.gameState = GameState::WatchingReplay;
                break;

            // Playing
            default:
            case 196:
                state.gameState = GameState::Playing;
                state.stageState = StageState::Stage;
                break;
        }
    }

    // GENERAL
    difficulty = ReadProcessMemoryInt(processHandle, DIFFICULTY);
    stage = ReadProcessMemoryInt(processHandle, STAGE);
    location = ReadProcessMemoryInt(processHandle, LOCATION);
    roundNum = ReadProcessMemoryInt(processHandle, ROUND_NUMBER);

    // PLAYER 1
    p1.chara = ReadProcessMemoryInt(processHandle, P1_CHARACTER);
    p1.altCol = ReadProcessMemoryInt(processHandle, P1_ALT_COLOUR);
    p1.wins = ReadProcessMemoryInt(processHandle, P1_WIN_COUNT);

    const TouhouAddress p1StatePtr = ReadProcessMemoryInt(processHandle, P1_STATE_POINTER);
    if (p1StatePtr != 0) {
        const int attempts = ReadProcessMemoryInt(processHandle, (p1StatePtr + P1_ATTEMPTS_REMAINING), 2);
        switch (attempts) {
            default:
            case 0:     p1.attempts = 0; break;
            case 16256: p1.attempts = 1; break;
            case 16384: p1.attempts = 2; break;
            case 16448: p1.attempts = 3; break;
            case 16512: p1.attempts = 4; break;
        }

        p1.score = ReadProcessMemoryInt(processHandle, (p1StatePtr + P1_SCORE_OFFSET));
        p1.gameOvers = ReadProcessMemoryInt(processHandle, (p1StatePtr + P1_GAMEOVERS_OFFSET));
    }

    const TouhouAddress p1LivesPtr = ReadProcessMemoryInt(processHandle, P1_LIVES_POINTER);
    if (p1LivesPtr != 0) {
        p1.lives = ReadProcessMemoryInt(processHandle, (p1StatePtr + P1_LIVES_OFFSET));
    }

    // PLAYER 2
    p2.chara = ReadProcessMemoryInt(processHandle, P2_CHARACTER);
    p2.altCol = ReadProcessMemoryInt(processHandle, P2_ALT_COLOUR);
    p2.wins = ReadProcessMemoryInt(processHandle, P2_WIN_COUNT);

    const TouhouAddress p2StatePtr = ReadProcessMemoryInt(processHandle, P2_STATE_POINTER);
    if (p2StatePtr != 0) {
        p2.score = ReadProcessMemoryInt(processHandle, (p2StatePtr + P2_SCORE_OFFSET));
        p2.gameOvers = ReadProcessMemoryInt(processHandle, (p2StatePtr + P2_GAMEOVERS_OFFSET));
    }

    const TouhouAddress p2LivesPtr = ReadProcessMemoryInt(processHandle, P2_LIVES_POINTER);
    if (p2LivesPtr != 0) {
        p2.lives = ReadProcessMemoryInt(processHandle, (p2StatePtr + P2_LIVES_OFFSET));
    }

    // Use the first human player for checking player data.
    bool const useP1 = (gameMode != GameModePoFV::MatchAsP2);

    switch (useP1 ? p1.chara : p2.chara) {
        default:
        case 0: state.character = Character::Reimu; break;
        case 1: state.character = Character::Marisa; break;
        case 2: state.character = Character::Sakuya; break;
        case 3: state.character = Character::Youmu; break;
        case 4: state.character = Character::Reisen; break;
        case 5: state.character = Character::Cirno; break;
        case 6: state.character = Character::Lyrica; break;
        case 7: state.character = Character::Mystia; break;
        case 8: state.character = Character::Tewi; break;
        case 9: state.character = Character::Yuuka; break;
        case 10: state.character = Character::Aya; break;
        case 11: state.character = Character::Medicine; break;
        case 12: state.character = Character::Komachi; break;
        case 13: state.character = Character::Eiki; break;
        case 14: state.character = Character::Merlin; break;
        case 15: state.character = Character::Lunasa; break;
    }

    // NOLINTNEXTLINE(readability-avoid-nested-conditional-operator)
    state.subCharacter = (useP1 ? p1.altCol == 1 : p2.altCol == 1) ? SubCharacter::AltColour : SubCharacter::None;
    state.score = (useP1 ? p1.score : p2.score);
    state.gameOvers = (useP1 ? p1.gameOvers : p2.gameOvers);

    if (gameMode == GameModePoFV::Normal) {
        state.lives = p1.attempts;
    }

    switch (difficulty) {
        default:
        case 0: state.difficulty = Difficulty::Easy; break;
        case 1: state.difficulty = Difficulty::Normal; break;
        case 2: state.difficulty = Difficulty::Hard; break;
        case 3: state.difficulty = Difficulty::Lunatic; break;
        case 4: state.difficulty = Difficulty::Extra; break;
    }
}

void Touhou09::setGameDetailsInfo(std::string& details) const {
    if (state.gameState != GameState::Playing) {
        // We just want to change how Playing is handled.
        // The rest is unchanged.
        TouhouBase::setGameDetailsInfo(details);
        return;
    }
    
    switch (gameMode) {
        // 1P Story mode
        case GameModePoFV::Normal:
        {
            details.append(getStageName());

            if (state.difficulty != Difficulty::Extra) {
                // normal play shows resources or score
                details.append(" - (");
                if (showScoreInsteadOfResources) {
                    details.append(createFormattedScore());
                }
                else {
                    details.append(std::to_string(p1.attempts));
                    details.append(" chances");
                }
                details.append(")");
            }
            break;
        }

        // Versus mode
        case GameModePoFV::Match:
        case GameModePoFV::MatchAsP2:
        {
            details.append(getStageName());
            break;
        }
    }
}

void Touhou09::setGameStateInfo(std::string& info) const {
    if (state.gameState != GameState::Playing) {
        // We just want to change how Playing is handled.
        // The rest is unchanged.
        TouhouBase::setGameStateInfo(info);
        return;
    }

    switch (gameMode) {
        // 1P Story mode
        case GameModePoFV::Normal:
        {
            info.append(th09_characterNames.at(p1.chara));
            if (state.difficulty != Difficulty::Extra) {
                info.append(" (");
                std::string p1Lives = std::to_string(static_cast<double>(p1.lives) / 2.0);
                p1Lives.resize(3); // lazy way to get 1 d.p.
                info.append(p1Lives);
                info.append(")");
            }

            info.append(" vs ");
            info.append(th09_characterNames.at(p2.chara));

            if (state.difficulty != Difficulty::Extra) {
                info.append(" (");
                std::string p2Lives = std::to_string(static_cast<double>(p2.lives) / 2.0);
                p2Lives.resize(3);
                info.append(p2Lives);
                info.append(")");
            }
            break;
        }

        // Versus mode
        case GameModePoFV::Match:
        case GameModePoFV::MatchAsP2:
        {
            info.append(th09_characterNames.at(p1.chara));
            info.append(" (");
            info.append(std::to_string(p1.wins));
            info.append(") vs ");
            info.append(th09_characterNames.at(p2.chara));
            info.append(" (");
            info.append(std::to_string(p2.wins));
            info.append(")");
            break;
        }
    }
}

std::string Touhou09::getStageName() const {
    if (gameMode == GameModePoFV::Normal) {
        // 1P Story mode
        std::string ret = (state.difficulty == Difficulty::Extra) ? "Extra Stage " : "Stage ";
        ret.append(std::to_string(stage + 1));
        return ret;
    }

    // Versus mode
    std::string ret = "Round ";
    ret.append(std::to_string(roundNum + 1));
    if (location < 14) {
        // location can be set to 255 before setting itself correctly
        ret.append(" - ");
        ret.append(th09_stageNames.at(location));
    }
    return ret;
}

std::string Touhou09::getBGMName() const {
    return th09_musicNames.at(bgm);
}
