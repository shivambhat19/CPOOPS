#include "BattleSystem.h"
#include "Boss.h"

#include <algorithm>

namespace el {

void BattleSystem::startBattle(std::unique_ptr<Character> player,
                               std::unique_ptr<Enemy> enemy,
                               const Inventory& sharedInventory) {
    m_player = std::move(player);
    m_enemy = std::move(enemy);
    m_inventory = sharedInventory;

    if (m_player) {
        m_player->resetForNewBattle();
    }
    if (m_enemy) {
        m_enemy->resetForNewBattle();
    }

    m_phase = TurnPhase::PlayerInput;
    m_turnNumber = 1;
    m_totalPlayerActions = 0;
    m_playerDefends = 0;
    m_consecutiveDefends = 0;
    m_lastBannerMessage = m_enemy ? (m_enemy->getName() + " approaches!") : "Battle Start!";
}

ActionResult BattleSystem::executePlayerAction(ActionType action) {
    ActionResult res;
    if (!m_player || !m_enemy || m_phase != TurnPhase::PlayerInput) {
        res.message = "Wait for your turn!";
        return res;
    }

    if (!m_player->isAlive() || !m_enemy->isAlive()) {
        return res;
    }

    switch (action) {
        case ActionType::NormalAttack:
            m_player->beginTurn();
            res = m_player->performNormalAttack(*m_enemy);
            m_consecutiveDefends = 0;
            break;

        case ActionType::HeavyAttack:
            if (m_player->getHeavyCooldown() > 0) {
                res.message = "Heavy Attack on cooldown!";
                break;
            }
            if (m_player->getStamina() < Character::HEAVY_STAMINA_COST) {
                res.message = "Not enough Stamina!";
                break;
            }
            m_player->beginTurn();
            res = m_player->performHeavyAttack(*m_enemy);
            if (res.success) {
                m_consecutiveDefends = 0;
            }
            break;

        case ActionType::SpecialAbility:
            if (m_player->getSpecialCooldown() > 0) {
                res.message = m_player->getSpecialName() + " is on cooldown!";
                break;
            }
            if (m_player->getMana() < m_player->getSpecialManaCost()) {
                res.message = "Not enough Mana!";
                break;
            }
            m_player->beginTurn();
            res = m_player->performSpecialAbility(*m_enemy);
            if (res.success) {
                m_consecutiveDefends = 0;
            }
            break;

        case ActionType::Defend:
            m_player->beginTurn();
            res = m_player->defend();
            if (res.success) {
                ++m_playerDefends;
                ++m_consecutiveDefends;
            }
            break;

        case ActionType::UsePotion: {
            if (m_inventory.getPotionCount() <= 0) {
                res.message = "No Potions left!";
                break;
            }
            if (m_player->getHp() >= m_player->getMaxHp()) {
                res.message = "HP is already full!";
                break;
            }
            m_player->beginTurn();
            std::string potMsg;
            int healed = 0;
            if (m_inventory.usePotion(*m_player, potMsg, healed)) {
                res.success = true;
                res.actionType = ActionType::UsePotion;
                res.actorName = m_player->getName();
                res.targetName = m_player->getName();
                res.actionName = "Potion";
                res.healingDone = healed;
                res.message = potMsg;
                m_consecutiveDefends = 0;
            } else {
                res.success = false;
                res.message = potMsg;
            }
            break;
        }
    }

    if (!res.success) {
        m_lastBannerMessage = res.message;
        return res;
    }

    ++m_totalPlayerActions;
    m_player->endTurn();
    m_lastBannerMessage = res.message;

    if (!m_enemy->isAlive()) {
        m_phase = TurnPhase::Victory;
    } else {
        m_phase = TurnPhase::PlayerAnimating;
    }
    return res;
}

ActionResult BattleSystem::executeEnemyTurn() {
    ActionResult res;
    if (!m_player || !m_enemy) {
        return res;
    }

    int burnTick = 0;
    // Process Burn DOT at start of enemy's turn
    if (m_enemy->isBurned()) {
        ActionResult burnRes = m_enemy->processBurnTick();
        burnTick = burnRes.damageDealt;
        if (!m_enemy->isAlive()) {
            burnRes.burnTickDamage = burnTick;
            burnRes.damageDealt = 0;
            m_lastBannerMessage = burnRes.message;
            m_phase = TurnPhase::Victory;
            return burnRes;
        }
    }

    // Check Freeze or Stun crowd control
    std::string ccMsg;
    bool wasFrozen = false;
    bool wasStunned = false;
    if (m_enemy->consumeControlSkip(ccMsg, wasFrozen, wasStunned)) {
        res.success = true;
        res.actorName = m_enemy->getName();
        res.targetName = m_player->getName();
        res.actionName = wasFrozen ? "Frozen" : "Stunned";
        res.appliedFreeze = wasFrozen;
        res.appliedStun = wasStunned;
        res.burnTickDamage = burnTick;
        res.message = ccMsg;
        m_enemy->endTurn();
        ++m_turnNumber;
        m_lastBannerMessage = ccMsg;
        m_phase = TurnPhase::EnemyAnimating;
        return res;
    }

    m_enemy->beginTurn();

    BattleContext ctx;
    ctx.playerHpRatio = static_cast<float>(m_player->getHp()) / static_cast<float>(std::max(1, m_player->getMaxHp()));
    ctx.enemyHpRatio = static_cast<float>(m_enemy->getHp()) / static_cast<float>(std::max(1, m_enemy->getMaxHp()));
    ctx.playerDefendFrequency = (m_totalPlayerActions > 0)
        ? static_cast<float>(m_playerDefends) / static_cast<float>(m_totalPlayerActions)
        : 0.0f;
    ctx.consecutivePlayerDefends = m_consecutiveDefends;
    ctx.turnNumber = m_turnNumber;

    const ActionType chosen = m_enemy->decideAction(ctx);
    switch (chosen) {
        case ActionType::HeavyAttack:
            res = m_enemy->performHeavyAttack(*m_player);
            break;
        case ActionType::SpecialAbility:
            res = m_enemy->performSpecialAbility(*m_player);
            break;
        case ActionType::Defend:
            res = m_enemy->defend();
            break;
        case ActionType::NormalAttack:
        default:
            res = m_enemy->performNormalAttack(*m_player);
            break;
    }

    res.burnTickDamage = burnTick;
    if (res.wasBlocked) {
        res.message = "You blocked the attack!";
    }

    m_enemy->endTurn();
    ++m_turnNumber;
    m_lastBannerMessage = res.message;

    if (!m_player->isAlive()) {
        m_phase = TurnPhase::Defeat;
    } else {
        m_phase = TurnPhase::EnemyAnimating;
    }
    return res;
}

bool BattleSystem::checkEnemyPhaseAnnouncement(std::string& outAnnouncement) {
    if (auto* boss = dynamic_cast<Boss*>(m_enemy.get())) {
        return boss->updatePhaseTransition(outAnnouncement);
    }
    return false;
}

} // namespace el
