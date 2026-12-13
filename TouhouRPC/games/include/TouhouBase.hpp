#pragma once

#include <Windows.h>
#include <TlHelp32.h>
#include <cstdint>
#include <string>

#include "Enums.hpp" // IWYU pragma: export
#include "Strings.hpp" // IWYU pragma: export

//! @brief Data structure that holds the main game variables we are looking out for the Discord presence.
struct StateData {
    //////////
    /// States of play: for the most basic functionality, it is required that gameState must at least correctly switch between MainMenu and Playing.
    
    //! @brief Main game state: In which mode the player is.
    GameState gameState{ GameState::MainMenu };
    //! @brief Current stage state: Main stage, midboss, boss.
    StageState stageState{ StageState::Stage };
    //! @brief Main menu state: In which main menu mode the player is.
    MainMenuState mainMenuState{ MainMenuState::TitleScreen };

    //////////
    /// Player details: all are required to be set.

    //! @brief Selected character.
    Character character{ Character::Reimu };
    //! @brief Selected sub-character / shot type.
    SubCharacter subCharacter{ SubCharacter::None };
    //! @brief Selected difficulty.
    Difficulty difficulty{ Difficulty::Easy };
    //! @brief Number of lives.
    int lives{ 0 };
    //! @brief Number of bombs.
    int bombs{ 0 };
    //! @brief Score.
    int score{ 0 };
    //! @brief Number of game overs for this run.
    int gameOvers{ 0 };

    //////////
    /// Photo details: Only used in photo-based games.

    //! @brief Current photo number / Current stage phase.
    //! Used by photo games only.
    int currentPhotoCount{ 0 };
    //! @brief Number of photos / phases to complete the stage.
    //! Used by photo games only.
    int requiredPhotoCount{ 0 };

    //////////
    /// ISC details : Main and sub items

    //! @brief Number of main item uses left.
    //! Used by Touhou14_3 only.
    int mainItemUses{ 0 };
    //! @brief Number of sub item uses left.
    //! Used by Touhou14_3 only.
    int subItemUses{ 0 };

    //////////
    /// The following strictly used for data that we care about changing for the sake of immediate update (i.e. not score)
    
    //! @brief Update important StateData values from another StateData instance.
    //! @param b The game state used for updating this instance.
    void updateImportantData(StateData const& b);
    //! @brief Check if this StateData instance holds the same important values as another StateData instance.
    //! Used for checking the equality between the previous and current game states for Discord presence updates.
    //! @param b The current game state.
    [[nodiscard]] bool isImportantDataEqual(StateData const& b) const;
};

//! @brief Basic class that creates the relations between the game, TouhouRPC, and Discord's Rich Presence
class TouhouBase {
public:
    explicit TouhouBase(PROCESSENTRY32W const& pe32);
    virtual ~TouhouBase();

    TouhouBase(const TouhouBase&) = delete;
    TouhouBase& operator=(const TouhouBase&) = delete;
    TouhouBase(TouhouBase&&) = delete;
    TouhouBase& operator=(TouhouBase&&) = delete;

    //! @brief Check if the program is still linked to the game.
    [[nodiscard]] bool isLinkedToProcess() const { return linkedToProcess; };

    //! @brief Check if the game is still running.
    [[nodiscard]] bool isStillRunning() const;

    //! @brief Get the Discord application ID.
    [[nodiscard]] virtual int64_t getClientId() const = 0;

    //! @brief Get the Discord game name.
    [[nodiscard]] virtual std::string getGameName() const = 0;

    //! @brief Read the data from the game process to update the game state.
    virtual void readDataFromGameProcess() = 0;

    //! @brief Get the current midboss name.
    [[nodiscard]] virtual std::string getMidbossName() const = 0;

    //! @brief Get the current boss name.
    [[nodiscard]] virtual std::string getBossName() const = 0;

    //! @brief Get the current stage name.
    [[nodiscard]] virtual std::string getStageName() const;

    //! @brief Get the current spell card name.
    //! This should just forward to correct tables in GameStrings, let the game decide how to grab them.
    //! To use for spell card pratice modes only.
    [[nodiscard]] virtual std::string getSpellCardName() const { return notSupported; }

    //! @brief Get the current track name.
    //! To use for music room mode only.
    [[nodiscard]] virtual std::string getBGMName() const { return notSupported; } // music room only

    //! @brief Get custom main menu resources.
    //! To use for games that need unique displays (photo games, LoLK pointdevice...).
    [[nodiscard]] virtual std::string getCustomMenuResources() const { return notSupported; } // e.g. StB menu information. Adds details on the "state" line.

    //! @brief Get custom in-game resources.
    //! To use fosetDetailst need unique displays (photo games, LoLK pointdevice...).
    [[nodiscard]] virtual std::string getCustomResources() const { return notSupported; } // e.g. LoLK Pointdevice retry counts. Will only replace when in lives/bombs display mode.

    //! @brief Check if the current game state was different than the previously read game state.
    virtual bool stateHasChangedSinceLastCheck();

    //! @brief Get the game "details" line for Discord presence.
    //! This corresponds to the first main line of data.
    virtual void setGameDetailsInfo(std::string& details) const;

    //! @brief Get the game "state" line for Discord presence.
    //! This corresponds to the second main line of data.
    virtual void setGameStateInfo(std::string& info) const;

    //! @brief Get the large icon data for Discord presence.
    //! @param icon The large icon name.
    //! @param text The large icon description.
    virtual void setLargeImageInfo(std::string& icon, std::string& text) const;

    //! @brief Get the small icon data for Discord presence.
    //! @param icon The small icon name.
    //! @param text The small icon description.
    virtual void setSmallImageInfo(std::string& icon, std::string& text) const;

    //! @brief Create a formatted score string based on generic calculation: "score*10 + gameOvers".
    [[nodiscard]] virtual std::string createFormattedScore() const;

    //! @brief Check if we should show the game cover as the large icon instead of anything else.
    [[nodiscard]] bool shouldShowCoverIcon() const;

protected:
    //! @brief The process handle, used to read the game's memory addresses.
    HANDLE processHandle;
    //! @brief The current game state.
    StateData state;
    //! @brief The previous game state. Used to check what changed between two memory reads.
    StateData prevState{ state };

    // TODO: Migrate non-duplicate values in StateData, or if the values are needed between function calls (menuState...)
    // move to specific game classes based on implementation. Most of these values were made to be temporary variables.
    int character{ 0 }; // Should be function-based.
    int stage{ 0 }; // Should be in StateData
    int prevStage{ 0 }; // Removed as stage will be defined in previous StateData
    int difficulty{ 0 }; // Should be function-based.
    int gameState{ 0 }; // Should be function-based.
    int stageFrames{ 0 }; // Should be function-based.
    int gameStateFrames{ 0 }; // Should be function-based.
    int menuState{ 1 }; // Should be function-based.

    //! @brief Check if the game "state" should show the score instead of player resources (lives/bombs).
    // TODO: make this a player driven option
    bool showScoreInsteadOfResources = false;

    const std::string notSupported{ "not supported" }; // derived classes can return this when they need to return a ref

private:
    bool linkedToProcess = false;
};

//! @brief Format an integer into a score string.
[[nodiscard]] std::string formatScore(int score);