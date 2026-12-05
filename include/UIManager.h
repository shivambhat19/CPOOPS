#pragma once

#include "BattleSystem.h"
#include "Character.h"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <array>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace el {

enum class GameMode {
    Story,
    Survival
};

enum class ScreenState {
    MainMenu,
    CharacterSelect,
    Battle,
    StoryCamp,
    WaveCleared,
    Victory,
    Defeat
};

struct UIButton {
    sf::FloatRect bounds;
    std::string label;
    std::string subLabel;
    sf::Color accentColor{139, 92, 246};
    bool enabled = true;
    bool selected = false;
    float hoverProgress = 0.0f;

    bool contains(sf::Vector2f pt) const {
        return bounds.contains(pt);
    }
};

struct AmbientParticle {
    sf::Vector2f pos;
    sf::Vector2f vel;
    float radius = 2.0f;
    float alpha = 150.0f;
    float life = 0.0f;
    float maxLife = 4.0f;
    sf::Color color{249, 115, 22};
};

struct FloatingNumber {
    sf::Vector2f pos;
    sf::Vector2f vel;
    std::string text;
    sf::Color color;
    unsigned int fontSize = 28;
    float life = 0.0f;
    float maxLife = 1.15f;
};

struct BattleParticle {
    sf::Vector2f pos;
    sf::Vector2f vel;
    float radius = 4.0f;
    float life = 0.0f;
    float maxLife = 0.65f;
    sf::Color color;
};

struct LightningBoltEffect {
    std::vector<sf::Vector2f> points;
    float life = 0.0f;
    float maxLife = 0.35f;
    sf::Color color;
};

struct ImpactShockwave {
    sf::Vector2f center;
    float maxRadius = 110.0f;
    float slashAngle = -35.0f;
    bool showSlash = true;
    float life = 0.0f;
    float maxLife = 0.38f;
    sf::Color color;
};

struct HeroPreviewCard {
    HeroClass heroClass;
    std::unique_ptr<Character> prototype;
    UIButton selectButton;
    sf::FloatRect cardRect;
    float hoverProgress = 0.0f;
};

struct BattleVisualState {
    float playerXOffset = 0.0f;
    float enemyXOffset = 0.0f;
    float playerHitFlash = 0.0f;
    float enemyHitFlash = 0.0f;
    float screenShake = 0.0f;

    float displayedPlayerHp = 100.0f;
    float displayedPlayerMana = 100.0f;
    float displayedPlayerStamina = 100.0f;
    float displayedEnemyHp = 100.0f;

    std::string bannerMessage;
    float bannerTimer = 0.0f;
    float advantageTimer = 0.0f;
    float critBannerTimer = 0.0f;
};

/**
 * Handles all SFML rendering, animations, particles, typography, and input hit-testing.
 * Strictly separated from game combat logic.
 */
class UIManager {
public:
    static constexpr float LOGICAL_WIDTH = 1280.0f;
    static constexpr float LOGICAL_HEIGHT = 720.0f;

    UIManager();
    ~UIManager() = default;

    bool loadAssets();

    void update(float dt, sf::Vector2f mousePos, ScreenState state, int selectedHeroIndex, const BattleSystem* battle);

    // Hit-testing helpers
    int hitTestMainMenu(sf::Vector2f mousePos) const;
    int hitTestCharacterSelectCard(sf::Vector2f mousePos) const;
    int hitTestCharacterSelectNav(sf::Vector2f mousePos) const;
    int hitTestBattleAction(sf::Vector2f mousePos) const; // 0..4 or -1
    int hitTestOverlayButton(sf::Vector2f mousePos, ScreenState state) const;

    // Battle visual effect triggers
    void triggerOverlayFade();
    void triggerScreenTransition();
    void resetBattleVisuals(const BattleSystem& battle);
    void triggerActionVisuals(const ActionResult& res, bool actorIsPlayer);
    void spawnFloatingText(sf::Vector2f pos, const std::string& text, sf::Color color, unsigned int fontSize = 28);
    void spawnElementalBurst(sf::Vector2f center, Element elem, bool large = false);
    void showBannerMessage(const std::string& msg, float duration = 2.4f);

    // Audio helpers
    void playSfx(const std::string& key, float volume = 65.0f);
    void toggleMute();
    bool isMuted() const { return m_muted; }
    void drawScreenTransition(sf::RenderTarget& target) const;

    // Render screens
    void renderMainMenu(sf::RenderTarget& target, int bestSurvivalWave);
    void renderCharacterSelect(sf::RenderTarget& target, GameMode mode, int selectedHeroIndex);
    void renderBattle(sf::RenderTarget& target,
                      const BattleSystem& battle,
                      GameMode mode,
                      int stageOrWave,
                      int totalStoryStages);
    void renderStoryCamp(sf::RenderTarget& target,
                         const Character& hero,
                         const Inventory& inv,
                         int nextStageIndex,
                         int totalStages,
                         int xp,
                         int xpNext,
                         int lastXpGained,
                         int lastCoinsGained,
                         bool leveledUp,
                         const std::string& nextEnemyName,
                         Element nextEnemyElement,
                         const std::string& feedbackMsg);
    void renderWaveCleared(sf::RenderTarget& target,
                           const Character& hero,
                           const Inventory& inv,
                           int clearedWave,
                           int bestWave,
                           bool leveledUp,
                           bool bonusPotion,
                           int healedBetweenWaves);
    void renderEndScreen(sf::RenderTarget& target,
                         bool isVictory,
                         GameMode mode,
                         const Character& hero,
                         int stageOrWaveReached,
                         int bestSurvivalWave,
                         bool isNewRecord);

    // Helper styling utilities
    static sf::Color getElementColor(Element elem);
    static sf::Color getElementGlowColor(Element elem);
    static std::string resolveAssetPath(const std::string& relativePath);
    static std::string getExecutableDir();

    const sf::Font& getDisplayFont() const { return m_displayFont; }
    const sf::Font& getUiFont() const { return m_uiFont; }
    const sf::Font& getUiBoldFont() const { return m_uiBoldFont; }

private:
    void initMainMenuButtons();
    void initCharacterSelectUI();
    void initBattleButtons();
    void initOverlayButtons();
    void createSmoothGlowTexture();

    void updateParticles(float dt);
    void updateBattleEffects(float dt, const BattleSystem* battle);
    void spawnAmbientParticle(bool randomY);

    void drawBackground(sf::RenderTarget& target, const std::string& bgKey, float dimAlpha, float zoomAmount) const;
    void drawAmbientParticles(sf::RenderTarget& target) const;
    void drawStyledButton(sf::RenderTarget& target, const UIButton& btn, float fontSize = 20.0f) const;
    void drawGlowCircle(sf::RenderTarget& target, sf::Vector2f center, float radius, sf::Color color) const;
    void drawProgressBar(sf::RenderTarget& target,
                         sf::Vector2f pos,
                         sf::Vector2f size,
                         float ratio,
                         sf::Color fillColor,
                         sf::Color trackColor = sf::Color(18, 24, 46, 230)) const;
    void drawCenteredText(sf::RenderTarget& target,
                          const sf::Font& font,
                          const std::string& str,
                          unsigned int size,
                          sf::Vector2f center,
                          sf::Color color,
                          bool withShadow = true) const;
    void drawLeftText(sf::RenderTarget& target,
                      const sf::Font& font,
                      const std::string& str,
                      unsigned int size,
                      sf::Vector2f pos,
                      sf::Color color,
                      bool withShadow = true) const;

    const sf::Texture* getTexture(const std::string& key) const;
    bool loadTextureWithFallback(const std::string& key, const std::string& path);
    void loadSoundWithFallback(const std::string& key, const std::string& path);

    sf::Font m_displayFont;
    sf::Font m_uiFont;
    sf::Font m_uiBoldFont;

    std::unordered_map<std::string, sf::Texture> m_textures;
    sf::Texture m_glowTexture;

    std::unordered_map<std::string, sf::SoundBuffer> m_soundBuffers;
    std::vector<std::unique_ptr<sf::Sound>> m_activeSounds;
    bool m_muted = false;

    std::array<UIButton, 3> m_mainMenuButtons;
    std::array<HeroPreviewCard, 4> m_heroCards;
    UIButton m_beginBattleButton;
    UIButton m_backToMenuButton;
    std::array<UIButton, 5> m_battleButtons;
    std::array<UIButton, 3> m_campUpgradeButtons;
    UIButton m_campNextButton;
    std::array<UIButton, 2> m_endScreenButtons;
    float m_overlayFade = 0.0f;
    float m_screenTransitionAlpha = 0.0f;

    std::vector<AmbientParticle> m_particles;
    std::vector<FloatingNumber> m_floatingNumbers;
    std::vector<BattleParticle> m_battleParticles;
    std::vector<LightningBoltEffect> m_lightningBolts;
    std::vector<ImpactShockwave> m_shockwaves;
    BattleVisualState m_battleVis;

    float m_elapsedTime = 0.0f;
};

} // namespace el
