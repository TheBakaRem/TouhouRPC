#include "Touhou08.hpp"

#include <string>

#include "TouhouBase.hpp"
#include "WindowsUtils.hpp"


Touhou08::Touhou08(PROCESSENTRY32W const& pe32) : TouhouBase(pe32) {}

void Touhou08::readDataFromGameProcess() {
    // To reset bossStateChange
    bool oldIsBoss{ false };
    int oldStage{ 0 };

    // PLAYER
    character = ReadProcessMemoryInt(processHandle, CHARACTER, 2);
    state.subCharacter = (character <= 3) ? SubCharacter::Team : SubCharacter::Solo;
    switch (character) {
        default:
        case 0: state.character = Character::Border; break;
        case 1: state.character = Character::Magic; break;
        case 2: state.character = Character::Scarlet; break;
        case 3: state.character = Character::Nether; break;
        case 4: state.character = Character::Reimu; break;
        case 5: state.character = Character::Yukari; break;
        case 6: state.character = Character::Marisa; break;
        case 7: state.character = Character::Alice; break;
        case 8: state.character = Character::Sakuya; break;
        case 9: state.character = Character::Remilia; break;
        case 10: state.character = Character::Youmu; break;
        case 11: state.character = Character::Yuyuko; break;
    }

    // DIFFICULTY
    difficulty = ReadProcessMemoryInt(processHandle, DIFFICULTY, 1);
    switch (difficulty) {
        default:
        case 0: state.difficulty = Difficulty::Easy; break;
        case 1: state.difficulty = Difficulty::Normal; break;
        case 2: state.difficulty = Difficulty::Hard; break;
        case 3: state.difficulty = Difficulty::Lunatic; break;
        case 4: state.difficulty = Difficulty::Extra; break;
    }

    // FRAMES
    oldStageFrames = stageFrames;
    stageFrames = ReadProcessMemoryInt(processHandle, STAGE_FRAMES);

    // STAGE
    oldStage = stage;
    if (oldStageFrames - stageFrames > 0) {
        oldStage = -1;
    }
    stage = ReadProcessMemoryInt(processHandle, STAGE, 1);
    if (stage != oldStage) {
        bossStateChange = 0;
    }

    // BOSS
    oldIsBoss = isBoss;
    isBoss = (ReadProcessMemoryInt(processHandle, BOSS_APPEARANCE, 1) != 0);
    if (oldIsBoss != isBoss) {
        bossStateChange++;
    }

    // menu mode being 2 implies we're in-game
    const int menuMode = ReadProcessMemoryInt(processHandle, MENU_MODE);

    // stage mode defines what type of mode we're playing
    const unsigned int stageMode = ReadProcessMemoryInt(processHandle, STAGE_MODE);

    // SPELL_CARD_ID
    if ((stageMode & STAGE_MODE_SPELL_PRACTICE_FLAG) != 0) {
        spellCardID = ReadProcessMemoryInt(processHandle, SPELLPRAC_CARD_ID, 2);
    }
    else {
        spellCardID = ReadProcessMemoryInt(processHandle, SPELL_CARD_ID);
    }

    if (menuMode != 2 || (stageMode & STAGE_MODE_DEMO_FLAG) != 0) {
        state.gameState = GameState::MainMenu;

        switch (menuMode) {
            default:
            case 1:
                state.mainMenuState = MainMenuState::TitleScreen;
                break;
            case 5:
                state.mainMenuState = MainMenuState::PlayerData;
                break;
            case 8:
                state.mainMenuState = MainMenuState::MusicRoom;
                break;
        }

        if (state.mainMenuState == MainMenuState::MusicRoom) {
            bgm = ReadProcessMemoryInt(processHandle, MUSIC_ROOM_TRACK);
        }
    }
    else {
        state.gameState = GameState::Playing;
        state.stageState = StageState::Stage;
    }

    if (state.gameState == GameState::Playing) {
        if ((stageMode & STAGE_MODE_SPELL_PRACTICE_FLAG) != 0) {
            state.gameState = GameState::SpellPractice;
        }
        else if ((stageMode & STAGE_MODE_PRACTICE_FLAG) != 0) {
            state.gameState = GameState::StagePractice;
        }
        else if ((stageMode & STAGE_MODE_REPLAY_FLAG) != 0) {
            state.gameState = GameState::WatchingReplay;
        }

        // boss
        if (isBoss) {
            // screw stage 5, 6B, ex
            if (stage == 5 || stage == 7 || stage == 8) {
                switch (bossStateChange) {
                    case 0: // for people who open in middle of a replay
                    case 1: // but really launch this before launching your game
                        state.stageState = StageState::Midboss;
                        break;
                    default:
                        state.stageState = StageState::Boss;
                        break;
                }
            }
            else {
                state.stageState = StageState::Boss;
            }
        }
    }

    // Read current game progress
    const TouhouAddress player_pointer = ReadProcessMemoryInt(processHandle, PLAYER_POINTER);
    if (player_pointer != 0) {
        // Behold zungramming: Lives and bombs are actually floats in memory.
        state.lives = static_cast<int>(ReadProcessMemoryFloat(processHandle, (player_pointer + 0x74)));
        state.bombs = static_cast<int>(ReadProcessMemoryFloat(processHandle, (player_pointer + 0x80)));
        state.score = ReadProcessMemoryInt(processHandle, player_pointer);
        state.gameOvers = ReadProcessMemoryInt(processHandle, (player_pointer + 0x28), 1);
    }
}

std::string Touhou08::getStageName() const {
    // Stage number is 0-indexed in this game for some reason
    // TODO: Verify this still works
    switch (stage) {
        case 0: return "Stage 1";
        case 1: return "Stage 2";
        case 2: return "Stage 3";
        case 3: return "Stage 4A";
        case 4: return "Stage 4B";
        case 5: return "Stage 5";
        case 6: return "Stage 6A";
        case 7: return "Stage 6B";
        case 8: return "Extra Stage";
        default: return "";
    };
}

std::string Touhou08::getMidbossName() const {
    switch (stage) {
        case 0: return "Wriggle Nightbug";
        case 1: return "Mystia Lorelei";
        case 2: return "Keine Kamishirasawa";
        case 3: return "Reimu Hakurei";
        case 4: return "Marisa Kirisame";
        case 5: return "Tewi Inaba";
        case 6:
        case 7: return "Eirin Yagokoro";
        case 8: return "Keine Kamishirasawa";
        default: return "";
    };
}

std::string Touhou08::getBossName() const {
    switch (stage) {
        case 0: return "Wriggle Nightbug";
        case 1: return "Mystia Lorelei";
        case 2: return "Keine Kamishirasawa";
        case 3: return "Reimu Hakurei";
        case 4: return "Marisa Kirisame";
        case 5: return "Reisen Udongein Inaba";
        case 6: return "Eirin Yagokoro";
        case 7: return "Kaguya Houraisan";
        case 8: return "Fujiwara no Mokou";
        default: return "";
    };
}

std::string Touhou08::getSpellCardName() const {
    return th08_spellCardName.at(spellCardID);
}

std::string Touhou08::getBGMName() const {
    return th08_musicNames.at(bgm);
}
