#pragma once

#include "BattleSystem.h"
#include "UIManager.h"
#include <SFML/Graphics.hpp>
#include <memory>

namespace el {

class Game {
public:
    static constexpr int STORY_STAGE_COUNT = 5;

    Game();
    ~Game() = default;

    void run();

private:
    void processEvents();
    void update(float dt);
    void render();
    void updateViewport(sf::Vector2u windowSize);

    void startNewRun();
    void startNextBattle();
    void handlePlayerBattleAction(ActionType action);
    void handleBattleVictory();
    void handleBattleDefeat();
    void handleCampAction(int buttonIndex);
    std::unique_ptr<Character> createHeroByIndex(int index) const;

    void loadBestSurvivalWave();
    void saveBestSurvivalWave();

    sf::RenderWindow m_window;
    sf::View m_view;
    UIManager m_ui;
    BattleSystem m_battle;

    ScreenState m_state = ScreenState::MainMenu;
    GameMode m_mode = GameMode::Story;
    int m_selectedHeroIndex = 0;
    int m_bestSurvivalWave = 0;

    // Campaign / Survival persistent run state
    std::unique_ptr<Character> m_runHero;
    Inventory m_runInventory;
    int m_stageOrWave = 0;
    int m_playerXp = 0;
    int m_xpToNextLevel = 100;
    int m_lastXpGained = 0;
    int m_lastCoinsGained = 0;
    bool m_lastLeveledUp = false;
    bool m_lastBonusPotion = false;
    int m_lastCarryoverHeal = 0;
    int m_carryoverHp = -1;
    bool m_isNewSurvivalRecord = false;
    std::string m_nextEnemyPreviewName;
    Element m_nextEnemyPreviewElement = Element::Dark;
    std::string m_campFeedbackMsg;

    float m_turnDelayTimer = 0.0f;
    sf::Vector2f m_mousePos{0.0f, 0.0f};
};

} // namespace el
