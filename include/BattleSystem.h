#pragma once

#include "Character.h"
#include "Enemy.h"
#include "Inventory.h"
#include <memory>
#include <string>

namespace el {

enum class TurnPhase {
    PlayerInput,
    PlayerAnimating,
    EnemyThinking,
    EnemyAnimating,
    Victory,
    Defeat
};

/**
 * Coordinates pure turn-based combat rules, resource checks, AI turns, and battle progression.
 * Contains zero SFML dependencies.
 */
class BattleSystem {
public:
    BattleSystem() = default;

    void startBattle(std::unique_ptr<Character> player,
                     std::unique_ptr<Enemy> enemy,
                     const Inventory& sharedInventory);

    // Returns action outcome; if res.success is false, player turn does NOT end (prevents invalid-action exploit)
    ActionResult executePlayerAction(ActionType action);
    ActionResult executeEnemyTurn();

    bool isPlayerTurnReady() const { return m_phase == TurnPhase::PlayerInput; }
    TurnPhase getPhase() const { return m_phase; }
    void setPhase(TurnPhase phase) { m_phase = phase; }

    Character* getPlayer() { return m_player.get(); }
    const Character* getPlayer() const { return m_player.get(); }
    Enemy* getEnemy() { return m_enemy.get(); }
    const Enemy* getEnemy() const { return m_enemy.get(); }
    Inventory& getInventory() { return m_inventory; }
    const Inventory& getInventory() const { return m_inventory; }

    int getTurnNumber() const { return m_turnNumber; }
    const std::string& getLastBannerMessage() const { return m_lastBannerMessage; }
    void setLastBannerMessage(std::string msg) { m_lastBannerMessage = std::move(msg); }

    bool checkEnemyPhaseAnnouncement(std::string& outAnnouncement);

private:
    std::unique_ptr<Character> m_player;
    std::unique_ptr<Enemy> m_enemy;
    Inventory m_inventory;

    TurnPhase m_phase = TurnPhase::PlayerInput;
    int m_turnNumber = 1;
    int m_totalPlayerActions = 0;
    int m_playerDefends = 0;
    int m_consecutiveDefends = 0;
    std::string m_lastBannerMessage;
};

} // namespace el
