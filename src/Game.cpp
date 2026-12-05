#include "Game.h"
#include "Assassin.h"
#include "Boss.h"
#include "FrostKnight.h"
#include "Mage.h"
#include "Warrior.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>

namespace el {

namespace {

sf::Vector2u computeInitialWindowSize() {
    const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
    if (desktop.x >= 1400u && desktop.y >= 840u) {
        return {1280u, 720u};
    }
    const float maxW = static_cast<float>(desktop.x) * 0.90f;
    const float maxH = static_cast<float>(desktop.y) * 0.82f;
    const float scale = std::min(maxW / 1280.0f, maxH / 720.0f);
    const unsigned int w = std::max(800u, static_cast<unsigned int>(1280.0f * scale));
    const unsigned int h = std::max(450u, (w * 9u) / 16u);
    return {w, h};
}

std::string getSurvivalRecordPath() {
    return (std::filesystem::path(UIManager::getExecutableDir()) / "survival_record.txt").string();
}

} // namespace

Game::Game()
    : m_window(sf::VideoMode(computeInitialWindowSize()),
               "Elemental Legends",
               sf::Style::Titlebar | sf::Style::Close | sf::Style::Resize)
    , m_view(sf::FloatRect({0.0f, 0.0f}, {UIManager::LOGICAL_WIDTH, UIManager::LOGICAL_HEIGHT})) {
    m_window.setFramerateLimit(60);

    const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
    const sf::Vector2u winSz = m_window.getSize();
    if (desktop.x > winSz.x && desktop.y > winSz.y) {
        const int posX = static_cast<int>((desktop.x - winSz.x) / 2);
        const int posY = std::max(0, static_cast<int>((desktop.y - winSz.y) / 2) - 24);
        m_window.setPosition({posX, posY});
    }

    updateViewport(m_window.getSize());
    m_ui.loadAssets();
    loadBestSurvivalWave();
}

void Game::loadBestSurvivalWave() {
    std::ifstream in(getSurvivalRecordPath());
    if (in.is_open()) {
        int val = 0;
        if (in >> val) {
            m_bestSurvivalWave = std::max(0, val);
        }
    }
}

void Game::saveBestSurvivalWave() {
    std::ofstream out(getSurvivalRecordPath());
    if (out.is_open()) {
        out << m_bestSurvivalWave << "\n";
    }
}

void Game::updateViewport(sf::Vector2u windowSize) {
    if (windowSize.x == 0 || windowSize.y == 0) return;

    const float targetRatio = UIManager::LOGICAL_WIDTH / UIManager::LOGICAL_HEIGHT;
    const float windowRatio = static_cast<float>(windowSize.x) / static_cast<float>(windowSize.y);

    float width = 1.0f;
    float height = 1.0f;
    float left = 0.0f;
    float top = 0.0f;

    if (windowRatio > targetRatio) {
        width = targetRatio / windowRatio;
        left = (1.0f - width) * 0.5f;
    } else {
        height = windowRatio / targetRatio;
        top = (1.0f - height) * 0.5f;
    }

    m_view.setViewport(sf::FloatRect({left, top}, {width, height}));
    m_window.setView(m_view);
}

std::unique_ptr<Character> Game::createHeroByIndex(int index) const {
    switch (index) {
        case 0: return std::make_unique<Warrior>();
        case 1: return std::make_unique<Mage>();
        case 2: return std::make_unique<Assassin>();
        case 3: return std::make_unique<FrostKnight>();
        default: return std::make_unique<Warrior>();
    }
}

void Game::startNewRun() {
    m_runHero = createHeroByIndex(m_selectedHeroIndex);
    m_runInventory.resetDefault();
    m_playerXp = 0;
    m_xpToNextLevel = 100;
    m_lastXpGained = 0;
    m_lastCoinsGained = 0;
    m_lastLeveledUp = false;
    m_lastBonusPotion = false;
    m_lastCarryoverHeal = 0;
    m_carryoverHp = -1;
    m_isNewSurvivalRecord = false;
    m_campFeedbackMsg.clear();
    m_stageOrWave = (m_mode == GameMode::Story) ? 0 : 1;
    startNextBattle();
}

void Game::startNextBattle() {
    if (!m_runHero) {
        m_runHero = createHeroByIndex(m_selectedHeroIndex);
    }

    std::unique_ptr<Enemy> enemy = (m_mode == GameMode::Story)
        ? Enemy::createStoryEnemy(m_stageOrWave)
        : Enemy::createSurvivalEnemy(m_stageOrWave);

    auto heroCopy = m_runHero->clone();
    m_battle.startBattle(std::move(heroCopy), std::move(enemy), m_runInventory);

    // In Survival Mode, preserve partial HP carryover across waves
    if (m_mode == GameMode::Survival && m_carryoverHp > 0 && m_battle.getPlayer()) {
        m_battle.getPlayer()->setHpForWaveCarryover(m_carryoverHp);
    }

    m_ui.resetBattleVisuals(m_battle);
    m_ui.triggerScreenTransition();
    m_turnDelayTimer = 0.0f;
    m_state = ScreenState::Battle;
}

void Game::handlePlayerBattleAction(ActionType action) {
    if (!m_battle.isPlayerTurnReady()) {
        return;
    }

    ActionResult res = m_battle.executePlayerAction(action);
    m_ui.triggerActionVisuals(res, true);

    if (res.success) {
        std::string bossAnnounce;
        if (m_battle.checkEnemyPhaseAnnouncement(bossAnnounce)) {
            m_ui.showBannerMessage(bossAnnounce, 3.0f);
        }

        if (m_battle.getPhase() == TurnPhase::PlayerAnimating) {
            m_turnDelayTimer = 0.72f;
        } else if (m_battle.getPhase() == TurnPhase::Victory) {
            m_turnDelayTimer = 1.15f;
        }
    }
}

void Game::handleBattleVictory() {
    m_runInventory = m_battle.getInventory();
    const Enemy* defeated = m_battle.getEnemy();
    const Character* battleHero = m_battle.getPlayer();

    m_lastXpGained = defeated ? defeated->getXpReward() : 50;
    m_lastCoinsGained = defeated ? defeated->getCoinReward() : 30;
    m_runInventory.addCoins(m_lastCoinsGained);

    m_playerXp += m_lastXpGained;
    m_lastLeveledUp = false;
    while (m_playerXp >= m_xpToNextLevel) {
        m_playerXp -= m_xpToNextLevel;
        m_xpToNextLevel += 60;
        m_runHero->applyLevelUpBonuses(m_runHero->getLevel() + 1);
        m_lastLeveledUp = true;
    }

    if (m_mode == GameMode::Story) {
        if (m_stageOrWave + 1 >= STORY_STAGE_COUNT) {
            m_ui.playSfx("victory", 75.0f);
            m_ui.triggerOverlayFade();
            m_state = ScreenState::Victory;
            return;
        }

        m_ui.playSfx("victory", 60.0f);
        ++m_stageOrWave;
        auto nextPreview = Enemy::createStoryEnemy(m_stageOrWave);
        m_nextEnemyPreviewName = nextPreview->getName();
        m_nextEnemyPreviewElement = nextPreview->getElement();
        m_campFeedbackMsg.clear();
        m_ui.triggerOverlayFade();
        m_state = ScreenState::StoryCamp;
    } else {
        if (m_stageOrWave > m_bestSurvivalWave) {
            m_bestSurvivalWave = m_stageOrWave;
            m_isNewSurvivalRecord = true;
            saveBestSurvivalWave();
        }

        m_ui.playSfx("victory", 60.0f);
        m_lastBonusPotion = (m_stageOrWave % 2 == 0);
        if (m_lastBonusPotion) {
            m_runInventory.addPotion(1, 65);
        }

        const int remainingHp = battleHero ? battleHero->getHp() : m_runHero->getMaxHp();
        const int maxHp = m_runHero->getMaxHp();
        const int missing = std::max(0, maxHp - remainingHp);
        const int healGain = m_lastLeveledUp ? missing : std::min(missing, 30 + static_cast<int>(missing * 0.45f));
        m_lastCarryoverHeal = healGain;
        m_carryoverHp = std::min(maxHp, remainingHp + healGain);
        m_runHero->setHpForWaveCarryover(m_carryoverHp);

        m_ui.triggerOverlayFade();
        m_state = ScreenState::WaveCleared;
    }
}

void Game::handleBattleDefeat() {
    if (m_mode == GameMode::Survival) {
        const int survived = std::max(0, m_stageOrWave - 1);
        if (survived > m_bestSurvivalWave) {
            m_bestSurvivalWave = survived;
            m_isNewSurvivalRecord = true;
            saveBestSurvivalWave();
        }
    }
    m_ui.playSfx("defeat", 70.0f);
    m_ui.triggerOverlayFade();
    m_state = ScreenState::Defeat;
}

void Game::handleCampAction(int buttonIndex) {
    if (buttonIndex == 3) {
        if (m_mode == GameMode::Survival) {
            ++m_stageOrWave;
        }
        startNextBattle();
        return;
    }

    if (m_state != ScreenState::StoryCamp) return;

    if (buttonIndex == 0) {
        if (m_runInventory.spendCoins(40)) {
            m_runHero->upgradeAttack(4);
            m_campFeedbackMsg = "Blade sharpened! Attack increased by +4.";
        } else {
            m_campFeedbackMsg = "Not enough Coins (need 40)!";
        }
    } else if (buttonIndex == 1) {
        if (m_runInventory.spendCoins(40)) {
            m_runHero->upgradeDefense(3);
            m_runHero->upgradeMaxHp(16);
            m_campFeedbackMsg = "Armor reinforced! +3 Defense and +16 Max HP.";
        } else {
            m_campFeedbackMsg = "Not enough Coins (need 40)!";
        }
    } else if (buttonIndex == 2) {
        if (m_runInventory.spendCoins(30)) {
            m_runInventory.addPotion(1, 65);
            m_campFeedbackMsg = "Purchased 1 Crimson Potion.";
        } else {
            m_campFeedbackMsg = "Not enough Coins (need 30)!";
        }
    }
}

void Game::run() {
    sf::Clock clock;
    while (m_window.isOpen()) {
        const float dt = std::min(0.05f, clock.restart().asSeconds());
        processEvents();
        update(dt);
        render();
    }
}

void Game::processEvents() {
    while (const std::optional event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_window.close();
        } else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
            updateViewport(resized->size);
        } else if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
            m_mousePos = m_window.mapPixelToCoords(moved->position, m_view);
        } else if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (pressed->button != sf::Mouse::Button::Left) continue;
            m_mousePos = m_window.mapPixelToCoords(pressed->position, m_view);

            if (m_state == ScreenState::MainMenu) {
                const int idx = m_ui.hitTestMainMenu(m_mousePos);
                if (idx == 0) {
                    m_ui.playSfx("click", 55.0f);
                    m_ui.triggerScreenTransition();
                    m_mode = GameMode::Story;
                    m_state = ScreenState::CharacterSelect;
                } else if (idx == 1) {
                    m_ui.playSfx("click", 55.0f);
                    m_ui.triggerScreenTransition();
                    m_mode = GameMode::Survival;
                    m_state = ScreenState::CharacterSelect;
                } else if (idx == 2) {
                    m_window.close();
                }
            } else if (m_state == ScreenState::CharacterSelect) {
                const int cardIdx = m_ui.hitTestCharacterSelectCard(m_mousePos);
                if (cardIdx >= 0) {
                    m_ui.playSfx("click", 50.0f);
                    m_selectedHeroIndex = cardIdx;
                } else {
                    const int nav = m_ui.hitTestCharacterSelectNav(m_mousePos);
                    if (nav == 1) {
                        m_ui.playSfx("click", 50.0f);
                        m_ui.triggerScreenTransition();
                        m_state = ScreenState::MainMenu;
                    } else if (nav == 0) {
                        m_ui.playSfx("click", 60.0f);
                        startNewRun();
                    }
                }
            } else if (m_state == ScreenState::Battle) {
                const int actIdx = m_ui.hitTestBattleAction(m_mousePos);
                if (actIdx >= 0) {
                    handlePlayerBattleAction(static_cast<ActionType>(actIdx));
                }
            } else if (m_state == ScreenState::StoryCamp || m_state == ScreenState::WaveCleared) {
                const int btn = m_ui.hitTestOverlayButton(m_mousePos, m_state);
                if (btn >= 0) {
                    m_ui.playSfx("click", 55.0f);
                    handleCampAction(btn);
                }
            } else if (m_state == ScreenState::Victory || m_state == ScreenState::Defeat) {
                const int btn = m_ui.hitTestOverlayButton(m_mousePos, m_state);
                if (btn == 0) {
                    m_ui.playSfx("click", 60.0f);
                    startNewRun();
                } else if (btn == 1) {
                    m_ui.playSfx("click", 55.0f);
                    m_ui.triggerScreenTransition();
                    m_state = ScreenState::MainMenu;
                }
            }
        } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::M) {
                m_ui.toggleMute();
            } else if (key->code == sf::Keyboard::Key::Escape) {
                if (m_state == ScreenState::MainMenu) {
                    m_window.close();
                } else {
                    m_ui.triggerScreenTransition();
                    m_state = ScreenState::MainMenu;
                }
            } else if (m_state == ScreenState::CharacterSelect) {
                if (key->code == sf::Keyboard::Key::Num1) { m_selectedHeroIndex = 0; m_ui.playSfx("click", 50.0f); }
                else if (key->code == sf::Keyboard::Key::Num2) { m_selectedHeroIndex = 1; m_ui.playSfx("click", 50.0f); }
                else if (key->code == sf::Keyboard::Key::Num3) { m_selectedHeroIndex = 2; m_ui.playSfx("click", 50.0f); }
                else if (key->code == sf::Keyboard::Key::Num4) { m_selectedHeroIndex = 3; m_ui.playSfx("click", 50.0f); }
                else if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Space) {
                    m_ui.playSfx("click", 60.0f);
                    startNewRun();
                }
            } else if (m_state == ScreenState::Battle) {
                if (key->code == sf::Keyboard::Key::Num1) handlePlayerBattleAction(ActionType::NormalAttack);
                else if (key->code == sf::Keyboard::Key::Num2) handlePlayerBattleAction(ActionType::HeavyAttack);
                else if (key->code == sf::Keyboard::Key::Num3) handlePlayerBattleAction(ActionType::SpecialAbility);
                else if (key->code == sf::Keyboard::Key::Num4) handlePlayerBattleAction(ActionType::Defend);
                else if (key->code == sf::Keyboard::Key::Num5) handlePlayerBattleAction(ActionType::UsePotion);
            } else if (m_state == ScreenState::StoryCamp || m_state == ScreenState::WaveCleared) {
                if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Space) {
                    m_ui.playSfx("click", 55.0f);
                    handleCampAction(3);
                }
            } else if (m_state == ScreenState::Victory || m_state == ScreenState::Defeat) {
                if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Space) {
                    m_ui.playSfx("click", 60.0f);
                    startNewRun();
                }
            }
        }
    }
}

void Game::update(float dt) {
    m_ui.update(dt, m_mousePos, m_state, m_selectedHeroIndex, &m_battle);

    if (m_state == ScreenState::Battle) {
        const TurnPhase phase = m_battle.getPhase();
        if (phase == TurnPhase::PlayerAnimating) {
            m_turnDelayTimer -= dt;
            if (m_turnDelayTimer <= 0.0f) {
                ActionResult enemyRes = m_battle.executeEnemyTurn();
                m_ui.triggerActionVisuals(enemyRes, false);
                std::string bossAnnounce;
                if (m_battle.checkEnemyPhaseAnnouncement(bossAnnounce)) {
                    m_ui.showBannerMessage(bossAnnounce, 3.0f);
                }
                if (m_battle.getPhase() == TurnPhase::EnemyAnimating) {
                    m_turnDelayTimer = 0.72f;
                } else {
                    m_turnDelayTimer = 1.15f;
                }
            }
        } else if (phase == TurnPhase::EnemyAnimating) {
            m_turnDelayTimer -= dt;
            if (m_turnDelayTimer <= 0.0f) {
                m_battle.setPhase(TurnPhase::PlayerInput);
            }
        } else if (phase == TurnPhase::Victory) {
            m_turnDelayTimer -= dt;
            if (m_turnDelayTimer <= 0.0f) {
                handleBattleVictory();
            }
        } else if (phase == TurnPhase::Defeat) {
            m_turnDelayTimer -= dt;
            if (m_turnDelayTimer <= 0.0f) {
                handleBattleDefeat();
            }
        }
    }
}

void Game::render() {
    m_window.clear(sf::Color(5, 7, 15));
    m_window.setView(m_view);

    if (m_state == ScreenState::MainMenu) {
        m_ui.renderMainMenu(m_window, m_bestSurvivalWave);
    } else if (m_state == ScreenState::CharacterSelect) {
        m_ui.renderCharacterSelect(m_window, m_mode, m_selectedHeroIndex);
    } else if (m_state == ScreenState::Battle) {
        m_ui.renderBattle(m_window, m_battle, m_mode, m_stageOrWave, STORY_STAGE_COUNT);
    } else if (m_state == ScreenState::StoryCamp && m_runHero) {
        m_ui.renderStoryCamp(m_window, *m_runHero, m_runInventory,
                             m_stageOrWave, STORY_STAGE_COUNT,
                             m_playerXp, m_xpToNextLevel,
                             m_lastXpGained, m_lastCoinsGained, m_lastLeveledUp,
                             m_nextEnemyPreviewName, m_nextEnemyPreviewElement,
                             m_campFeedbackMsg);
    } else if (m_state == ScreenState::WaveCleared && m_runHero) {
        m_ui.renderWaveCleared(m_window, *m_runHero, m_runInventory,
                               m_stageOrWave, m_bestSurvivalWave,
                               m_lastLeveledUp, m_lastBonusPotion, m_lastCarryoverHeal);
    } else if ((m_state == ScreenState::Victory || m_state == ScreenState::Defeat) && m_runHero) {
        m_ui.renderEndScreen(m_window, m_state == ScreenState::Victory, m_mode,
                             *m_runHero, m_stageOrWave, m_bestSurvivalWave, m_isNewSurvivalRecord);
    }

    m_ui.drawScreenTransition(m_window);
    m_window.display();
}

} // namespace el
