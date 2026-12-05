#include "UIManager.h"
#include "Assassin.h"
#include "Boss.h"
#include "FrostKnight.h"
#include "Mage.h"
#include "Warrior.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <random>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace el {

namespace {

std::mt19937& uiRng() {
    static std::mt19937 rng{std::random_device{}()};
    return rng;
}

float randRange(float lo, float hi) {
    std::uniform_real_distribution<float> dist(lo, hi);
    return dist(uiRng());
}

sf::Color lerpColor(sf::Color a, sf::Color b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return sf::Color(
        static_cast<std::uint8_t>(a.r + (b.r - a.r) * t),
        static_cast<std::uint8_t>(a.g + (b.g - a.g) * t),
        static_cast<std::uint8_t>(a.b + (b.b - a.b) * t),
        static_cast<std::uint8_t>(a.a + (b.a - a.a) * t)
    );
}

std::vector<std::string> wrapText(const sf::Font& font,
                                  const std::string& text,
                                  unsigned int charSize,
                                  float maxWidth) {
    std::vector<std::string> lines;
    std::string current;
    std::string word;

    auto flushWord = [&]() {
        if (word.empty()) return;
        std::string candidate = current.empty() ? word : current + " " + word;
        sf::Text probe(font, sf::String::fromUtf8(candidate.begin(), candidate.end()), charSize);
        if (probe.getLocalBounds().size.x > maxWidth && !current.empty()) {
            lines.push_back(current);
            current = word;
        } else {
            current = candidate;
        }
        word.clear();
    };

    for (char ch : text) {
        if (ch == ' ') {
            flushWord();
        } else {
            word.push_back(ch);
        }
    }
    flushWord();
    if (!current.empty()) {
        lines.push_back(current);
    }
    return lines;
}

} // namespace

UIManager::UIManager() {
    initMainMenuButtons();
    initCharacterSelectUI();
    initBattleButtons();
    initOverlayButtons();

    m_particles.reserve(52);
    for (int i = 0; i < 52; ++i) {
        spawnAmbientParticle(true);
    }
}

void UIManager::createSmoothGlowTexture() {
    const unsigned int sz = 128;
    sf::Image img({sz, sz}, sf::Color(0, 0, 0, 0));
    const float half = static_cast<float>(sz) * 0.5f;
    for (unsigned int y = 0; y < sz; ++y) {
        for (unsigned int x = 0; x < sz; ++x) {
            const float dx = (static_cast<float>(x) + 0.5f - half) / half;
            const float dy = (static_cast<float>(y) + 0.5f - half) / half;
            const float d2 = dx * dx + dy * dy;
            if (d2 >= 1.0f) continue;
            const float falloff = std::pow(1.0f - d2, 2.2f);
            img.setPixel({x, y}, sf::Color(255, 255, 255, static_cast<std::uint8_t>(std::round(falloff * 255.0f))));
        }
    }
    if (m_glowTexture.loadFromImage(img)) {
        m_glowTexture.setSmooth(true);
    }
}

std::string UIManager::getExecutableDir() {
#ifdef _WIN32
    wchar_t buf[MAX_PATH]{};
    const DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (len > 0 && len < MAX_PATH) {
        std::filesystem::path exePath(buf);
        return exePath.parent_path().string();
    }
#endif
    return ".";
}

std::string UIManager::resolveAssetPath(const std::string& relativePath) {
    namespace fs = std::filesystem;
    std::error_code ec;

    fs::path rel(relativePath);
    if (fs::exists(rel, ec)) {
        return rel.string();
    }

    const fs::path exeDir(getExecutableDir());
    const std::array<fs::path, 3> exeCandidates = {
        exeDir / rel,
        exeDir / ".." / rel,
        exeDir / ".." / ".." / rel
    };
    for (const auto& candidate : exeCandidates) {
        if (fs::exists(candidate, ec)) {
            return candidate.lexically_normal().string();
        }
    }

#ifdef EL_SOURCE_ROOT
    const fs::path srcCandidate = fs::path(EL_SOURCE_ROOT) / rel;
    if (fs::exists(srcCandidate, ec)) {
        return srcCandidate.lexically_normal().string();
    }
#endif

    return relativePath;
}

bool UIManager::loadAssets() {
    createSmoothGlowTexture();

    auto loadFontFallback = [](sf::Font& font, const std::string& localPath, const std::string& sysPath) {
        const std::string resolved = resolveAssetPath(localPath);
        if (font.openFromFile(resolved)) return true;
        return font.openFromFile(sysPath);
    };

    bool fontsOk = true;
    fontsOk &= loadFontFallback(m_displayFont, "assets/fonts/georgiab.ttf", "C:/Windows/Fonts/georgiab.ttf");
    fontsOk &= loadFontFallback(m_uiFont, "assets/fonts/segoeui.ttf", "C:/Windows/Fonts/segoeui.ttf");
    fontsOk &= loadFontFallback(m_uiBoldFont, "assets/fonts/segoeuib.ttf", "C:/Windows/Fonts/segoeuib.ttf");

    bool texturesOk = true;
    texturesOk &= loadTextureWithFallback("menu_bg", "assets/backgrounds/menu_bg.png");
    texturesOk &= loadTextureWithFallback("arena_bg", "assets/backgrounds/arena_bg.png");

    texturesOk &= loadTextureWithFallback("warrior", "assets/images/warrior.png");
    texturesOk &= loadTextureWithFallback("mage", "assets/images/mage.png");
    texturesOk &= loadTextureWithFallback("assassin", "assets/images/assassin.png");
    texturesOk &= loadTextureWithFallback("frost_knight", "assets/images/frost_knight.png");

    texturesOk &= loadTextureWithFallback("golem", "assets/images/golem.png");
    texturesOk &= loadTextureWithFallback("drake", "assets/images/drake.png");
    texturesOk &= loadTextureWithFallback("demon", "assets/images/demon.png");
    texturesOk &= loadTextureWithFallback("wraith", "assets/images/wraith.png");
    texturesOk &= loadTextureWithFallback("boss", "assets/images/boss.png");

    loadSoundWithFallback("click", "assets/sounds/click.wav");
    loadSoundWithFallback("attack", "assets/sounds/attack.wav");
    loadSoundWithFallback("heavy", "assets/sounds/heavy.wav");
    loadSoundWithFallback("fire", "assets/sounds/fire.wav");
    loadSoundWithFallback("ice", "assets/sounds/ice.wav");
    loadSoundWithFallback("lightning", "assets/sounds/lightning.wav");
    loadSoundWithFallback("earth", "assets/sounds/earth.wav");
    loadSoundWithFallback("dark", "assets/sounds/dark.wav");
    loadSoundWithFallback("defend", "assets/sounds/defend.wav");
    loadSoundWithFallback("potion", "assets/sounds/potion.wav");
    loadSoundWithFallback("victory", "assets/sounds/victory.wav");
    loadSoundWithFallback("defeat", "assets/sounds/defeat.wav");

    return fontsOk && texturesOk;
}

void UIManager::loadSoundWithFallback(const std::string& key, const std::string& path) {
    sf::SoundBuffer buf;
    const std::string resolved = resolveAssetPath(path);
    if (buf.loadFromFile(resolved)) {
        m_soundBuffers.emplace(key, std::move(buf));
    }
}

void UIManager::playSfx(const std::string& key, float volume) {
    if (m_muted) return;

    // Prune finished sound instances
    m_activeSounds.erase(
        std::remove_if(m_activeSounds.begin(), m_activeSounds.end(),
                       [](const std::unique_ptr<sf::Sound>& s) {
                           return !s || s->getStatus() == sf::SoundSource::Status::Stopped;
                       }),
        m_activeSounds.end());

    auto it = m_soundBuffers.find(key);
    if (it == m_soundBuffers.end()) return;

    auto snd = std::make_unique<sf::Sound>(it->second);
    snd->setVolume(std::clamp(volume, 0.0f, 100.0f));
    snd->play();
    m_activeSounds.push_back(std::move(snd));
}

void UIManager::toggleMute() {
    m_muted = !m_muted;
    if (m_muted) {
        m_activeSounds.clear();
    }
}

void UIManager::triggerScreenTransition() {
    m_screenTransitionAlpha = 210.0f;
}

void UIManager::drawScreenTransition(sf::RenderTarget& target) const {
    if (m_screenTransitionAlpha > 2.0f) {
        sf::RectangleShape veil({LOGICAL_WIDTH, LOGICAL_HEIGHT});
        veil.setFillColor(sf::Color(5, 7, 15, static_cast<std::uint8_t>(std::clamp(m_screenTransitionAlpha, 0.0f, 255.0f))));
        target.draw(veil);
    }
}

bool UIManager::loadTextureWithFallback(const std::string& key, const std::string& path) {
    sf::Texture tex;
    const std::string resolved = resolveAssetPath(path);
    if (!tex.loadFromFile(resolved)) {
        std::cerr << "Warning: failed to load texture: " << resolved << "\n";
        return false;
    }
    tex.setSmooth(true);
    (void)tex.generateMipmap();
    m_textures.emplace(key, std::move(tex));
    return true;
}

const sf::Texture* UIManager::getTexture(const std::string& key) const {
    auto it = m_textures.find(key);
    return (it != m_textures.end()) ? &it->second : nullptr;
}

sf::Color UIManager::getElementColor(Element elem) {
    switch (elem) {
        case Element::Fire:      return sf::Color(249, 115, 22);
        case Element::Earth:     return sf::Color(217, 119, 6);
        case Element::Lightning: return sf::Color(56, 189, 248);
        case Element::Ice:       return sf::Color(96, 165, 250);
        case Element::Dark:      return sf::Color(168, 85, 247);
    }
    return sf::Color(139, 92, 246);
}

sf::Color UIManager::getElementGlowColor(Element elem) {
    sf::Color base = getElementColor(elem);
    base.a = 95;
    return base;
}

void UIManager::initMainMenuButtons() {
    const float btnW = 300.0f;
    const float btnH = 56.0f;
    const float startX = (LOGICAL_WIDTH - btnW) * 0.5f;
    const float startY = 365.0f;
    const float gap = 18.0f;

    m_mainMenuButtons[0] = UIButton{
        {{startX, startY}, {btnW, btnH}},
        "PLAY",
        "Story Campaign",
        sf::Color(139, 92, 246),
        true,
        false,
        0.0f
    };
    m_mainMenuButtons[1] = UIButton{
        {{startX, startY + (btnH + gap)}, {btnW, btnH}},
        "SURVIVAL",
        "Endless Waves",
        sf::Color(56, 189, 248),
        true,
        false,
        0.0f
    };
    m_mainMenuButtons[2] = UIButton{
        {{startX, startY + 2.0f * (btnH + gap)}, {btnW, btnH}},
        "EXIT",
        "",
        sf::Color(249, 115, 22),
        true,
        false,
        0.0f
    };
}

void UIManager::initCharacterSelectUI() {
    m_heroCards[0].heroClass = HeroClass::Warrior;
    m_heroCards[0].prototype = std::make_unique<Warrior>();
    m_heroCards[1].heroClass = HeroClass::Mage;
    m_heroCards[1].prototype = std::make_unique<Mage>();
    m_heroCards[2].heroClass = HeroClass::Assassin;
    m_heroCards[2].prototype = std::make_unique<Assassin>();
    m_heroCards[3].heroClass = HeroClass::FrostKnight;
    m_heroCards[3].prototype = std::make_unique<FrostKnight>();

    const float cardW = 266.0f;
    const float cardH = 445.0f;
    const float gap = 24.0f;
    const float totalW = 4.0f * cardW + 3.0f * gap;
    const float startX = (LOGICAL_WIDTH - totalW) * 0.5f;
    const float cardY = 122.0f;

    for (std::size_t i = 0; i < m_heroCards.size(); ++i) {
        const float x = startX + static_cast<float>(i) * (cardW + gap);
        m_heroCards[i].cardRect = sf::FloatRect({x, cardY}, {cardW, cardH});

        const float btnW = cardW - 44.0f;
        const float btnH = 42.0f;
        m_heroCards[i].selectButton = UIButton{
            {{x + 22.0f, cardY + cardH - btnH - 18.0f}, {btnW, btnH}},
            "SELECT",
            "",
            getElementColor(m_heroCards[i].prototype->getElement()),
            true,
            false,
            0.0f
        };
    }

    m_beginBattleButton = UIButton{
        {{(LOGICAL_WIDTH - 290.0f) * 0.5f, 612.0f}, {290.0f, 54.0f}},
        "ENTER ARENA",
        "",
        sf::Color(249, 115, 22),
        true,
        false,
        0.0f
    };

    m_backToMenuButton = UIButton{
        {{48.0f, 34.0f}, {122.0f, 40.0f}},
        "BACK",
        "",
        sf::Color(100, 116, 139),
        true,
        false,
        0.0f
    };
}

void UIManager::initBattleButtons() {
    const float btnW = 212.0f;
    const float btnH = 68.0f;
    const float gap = 18.0f;
    const float totalW = 5.0f * btnW + 4.0f * gap;
    const float startX = (LOGICAL_WIDTH - totalW) * 0.5f;
    const float y = 626.0f;

    const std::array<std::string, 5> labels = {
        "ATTACK", "HEAVY ATTACK", "SPECIAL", "DEFEND", "POTION"
    };
    const std::array<sf::Color, 5> colors = {
        sf::Color(56, 189, 248),
        sf::Color(249, 115, 22),
        sf::Color(168, 85, 247),
        sf::Color(96, 165, 250),
        sf::Color(225, 68, 92)
    };

    for (std::size_t i = 0; i < 5; ++i) {
        m_battleButtons[i] = UIButton{
            {{startX + static_cast<float>(i) * (btnW + gap), y}, {btnW, btnH}},
            labels[i],
            "",
            colors[i],
            true,
            false,
            0.0f
        };
    }
}

void UIManager::initOverlayButtons() {
    const float cardW = 248.0f;
    const float cardH = 88.0f;
    const float gap = 22.0f;
    const float totalW = 3.0f * cardW + 2.0f * gap;
    const float startX = (LOGICAL_WIDTH - totalW) * 0.5f;
    const float y = 415.0f;

    m_campUpgradeButtons[0] = UIButton{
        {{startX, y}, {cardW, cardH}},
        "SHARPEN BLADE",
        "+4 ATK  •  40 Coins",
        sf::Color(249, 115, 22),
        true,
        false,
        0.0f
    };
    m_campUpgradeButtons[1] = UIButton{
        {{startX + cardW + gap, y}, {cardW, cardH}},
        "REINFORCE ARMOR",
        "+3 DEF, +16 HP  •  40 Coins",
        sf::Color(56, 189, 248),
        true,
        false,
        0.0f
    };
    m_campUpgradeButtons[2] = UIButton{
        {{startX + 2.0f * (cardW + gap), y}, {cardW, cardH}},
        "CRIMSON POTION",
        "+1 Potion  •  30 Coins",
        sf::Color(225, 68, 92),
        true,
        false,
        0.0f
    };

    m_campNextButton = UIButton{
        {{(LOGICAL_WIDTH - 290.0f) * 0.5f, 558.0f}, {290.0f, 56.0f}},
        "NEXT BATTLE",
        "",
        sf::Color(139, 92, 246),
        true,
        false,
        0.0f
    };

    m_endScreenButtons[0] = UIButton{
        {{LOGICAL_WIDTH * 0.5f - 290.0f, 540.0f}, {264.0f, 54.0f}},
        "PLAY AGAIN",
        "",
        sf::Color(139, 92, 246),
        true,
        false,
        0.0f
    };
    m_endScreenButtons[1] = UIButton{
        {{LOGICAL_WIDTH * 0.5f + 26.0f, 540.0f}, {264.0f, 54.0f}},
        "MAIN MENU",
        "",
        sf::Color(100, 116, 139),
        true,
        false,
        0.0f
    };
}

void UIManager::triggerOverlayFade() {
    m_overlayFade = 0.0f;
}

void UIManager::spawnAmbientParticle(bool randomY) {
    AmbientParticle p;
    p.pos = {randRange(0.0f, LOGICAL_WIDTH),
             randomY ? randRange(0.0f, LOGICAL_HEIGHT) : LOGICAL_HEIGHT + randRange(5.0f, 40.0f)};
    p.vel = {randRange(-14.0f, 14.0f), randRange(-42.0f, -16.0f)};
    p.radius = randRange(1.5f, 3.6f);
    p.maxLife = randRange(5.0f, 11.0f);
    p.life = randomY ? randRange(0.0f, p.maxLife) : 0.0f;

    const float pick = randRange(0.0f, 1.0f);
    if (pick < 0.42f) {
        p.color = sf::Color(249, 115, 22);
    } else if (pick < 0.74f) {
        p.color = sf::Color(139, 92, 246);
    } else {
        p.color = sf::Color(56, 189, 248);
    }
    p.alpha = randRange(90.0f, 195.0f);
    m_particles.push_back(p);
}

void UIManager::updateParticles(float dt) {
    for (auto& p : m_particles) {
        p.life += dt;
        p.pos.x += (p.vel.x + std::sin(m_elapsedTime * 1.4f + p.pos.y * 0.02f) * 8.0f) * dt;
        p.pos.y += p.vel.y * dt;

        if (p.life >= p.maxLife || p.pos.y < -20.0f) {
            p.pos = {randRange(0.0f, LOGICAL_WIDTH), LOGICAL_HEIGHT + randRange(5.0f, 35.0f)};
            p.life = 0.0f;
        }
    }
}

void UIManager::resetBattleVisuals(const BattleSystem& battle) {
    m_floatingNumbers.clear();
    m_battleParticles.clear();
    m_lightningBolts.clear();
    m_shockwaves.clear();
    m_battleVis = BattleVisualState{};

    if (const auto* p = battle.getPlayer()) {
        m_battleVis.displayedPlayerHp = static_cast<float>(p->getHp());
        m_battleVis.displayedPlayerMana = static_cast<float>(p->getMana());
        m_battleVis.displayedPlayerStamina = static_cast<float>(p->getStamina());
    }
    if (const auto* e = battle.getEnemy()) {
        m_battleVis.displayedEnemyHp = static_cast<float>(e->getHp());
    }
    m_battleVis.bannerMessage = battle.getLastBannerMessage();
    m_battleVis.bannerTimer = 2.5f;
}

void UIManager::showBannerMessage(const std::string& msg, float duration) {
    m_battleVis.bannerMessage = msg;
    m_battleVis.bannerTimer = duration;
}

void UIManager::spawnFloatingText(sf::Vector2f pos, const std::string& text, sf::Color color, unsigned int fontSize) {
    FloatingNumber fn;
    fn.pos = pos;
    fn.vel = {randRange(-16.0f, 16.0f), -68.0f};
    fn.text = text;
    fn.color = color;
    fn.fontSize = fontSize;
    fn.maxLife = 1.25f;
    m_floatingNumbers.push_back(fn);
}

void UIManager::spawnElementalBurst(sf::Vector2f center, Element elem, bool large) {
    const sf::Color elemColor = getElementColor(elem);
    const int count = large ? 38 : 22;

    for (int i = 0; i < count; ++i) {
        const float angle = randRange(0.0f, 6.283185f);
        const float speed = randRange(large ? 110.0f : 70.0f, large ? 330.0f : 220.0f);
        BattleParticle bp;
        bp.pos = center + sf::Vector2f{randRange(-18.0f, 18.0f), randRange(-26.0f, 26.0f)};
        bp.vel = {std::cos(angle) * speed, std::sin(angle) * speed - 35.0f};
        bp.radius = randRange(large ? 3.2f : 2.2f, large ? 7.5f : 5.2f);
        bp.maxLife = randRange(0.42f, 0.85f);
        bp.color = (i % 3 == 0) ? sf::Color(255, 240, 210) : elemColor;
        m_battleParticles.push_back(bp);
    }

    if (elem == Element::Lightning || elem == Element::Dark) {
        LightningBoltEffect bolt;
        bolt.color = (elem == Element::Lightning) ? sf::Color(125, 211, 252) : sf::Color(192, 132, 252);
        bolt.maxLife = 0.32f;
        sf::Vector2f start{center.x + randRange(-55.0f, 55.0f), center.y - 180.0f};
        bolt.points.push_back(start);
        const int segs = 7;
        for (int s = 1; s < segs; ++s) {
            const float t = static_cast<float>(s) / static_cast<float>(segs);
            bolt.points.push_back({
                start.x + (center.x - start.x) * t + randRange(-28.0f, 28.0f),
                start.y + (center.y - start.y) * t
            });
        }
        bolt.points.push_back(center);
        m_lightningBolts.push_back(bolt);
    }

    ImpactShockwave wave;
    wave.center = center;
    wave.maxRadius = large ? 150.0f : 96.0f;
    wave.slashAngle = randRange(-55.0f, -20.0f);
    wave.showSlash = true;
    wave.maxLife = large ? 0.42f : 0.30f;
    wave.color = elemColor;
    m_shockwaves.push_back(wave);
}

void UIManager::triggerActionVisuals(const ActionResult& res, bool actorIsPlayer) {
    const sf::Vector2f playerCenter{315.0f, 345.0f};
    const sf::Vector2f enemyCenter{965.0f, 335.0f};
    const sf::Vector2f targetPos = actorIsPlayer ? enemyCenter : playerCenter;

    showBannerMessage(res.message, 2.5f);

    if (res.burnTickDamage > 0) {
        spawnFloatingText({enemyCenter.x + 25.0f, enemyCenter.y - 105.0f},
                          "-" + std::to_string(res.burnTickDamage) + " BURN",
                          sf::Color(251, 146, 60), 22);
        spawnElementalBurst(enemyCenter, Element::Fire, false);
    }

    if (!res.success) {
        return;
    }

    if (res.actionType == ActionType::UsePotion) {
        playSfx("potion", 68.0f);
        spawnFloatingText({playerCenter.x, playerCenter.y - 90.0f},
                          "+" + std::to_string(res.healingDone) + " HP",
                          sf::Color(74, 222, 128), 30);
        spawnElementalBurst(playerCenter, Element::Ice, false);
        return;
    }

    if (res.actionType == ActionType::Defend) {
        playSfx("defend", 62.0f);
        spawnFloatingText({actorIsPlayer ? playerCenter.x : enemyCenter.x, 245.0f},
                          "GUARDING",
                          sf::Color(96, 165, 250), 22);
        return;
    }

    if (res.appliedFreeze && res.damageDealt == 0) {
        playSfx("ice", 55.0f);
        spawnFloatingText({enemyCenter.x, enemyCenter.y - 90.0f}, "FROZEN", sf::Color(125, 211, 252), 26);
        spawnElementalBurst(enemyCenter, Element::Ice, false);
        return;
    }
    if (res.appliedStun && res.damageDealt == 0) {
        playSfx("earth", 55.0f);
        spawnFloatingText({enemyCenter.x, enemyCenter.y - 90.0f}, "STUNNED", sf::Color(251, 191, 36), 26);
        return;
    }
    if (res.burnTickDamage > 0 && res.damageDealt == 0 && !actorIsPlayer) {
        playSfx("fire", 55.0f);
        return;
    }

    if (res.actionType == ActionType::SpecialAbility) {
        switch (res.effectElement) {
            case Element::Fire:      playSfx("fire", 74.0f); break;
            case Element::Ice:       playSfx("ice", 74.0f); break;
            case Element::Lightning: playSfx("lightning", 74.0f); break;
            case Element::Earth:     playSfx("earth", 74.0f); break;
            case Element::Dark:      playSfx("dark", 74.0f); break;
        }
    } else if (res.actionType == ActionType::HeavyAttack) {
        playSfx("heavy", 72.0f);
    } else if (res.wasBlocked) {
        playSfx("defend", 65.0f);
    } else {
        playSfx("attack", 65.0f);
    }

    if (actorIsPlayer) {
        m_battleVis.playerXOffset = (res.actionType == ActionType::SpecialAbility) ? 165.0f : 135.0f;
        m_battleVis.enemyHitFlash = 0.28f;
    } else {
        m_battleVis.enemyXOffset = -135.0f;
        m_battleVis.playerHitFlash = 0.28f;
    }

    if (res.wasCritical || res.actionType == ActionType::HeavyAttack || res.actionType == ActionType::SpecialAbility) {
        m_battleVis.screenShake = res.wasCritical ? 11.0f : 6.5f;
    }

    const bool bigBurst = (res.actionType == ActionType::SpecialAbility || res.elementalAdvantage || res.wasCritical);
    spawnElementalBurst(targetPos, res.effectElement, bigBurst);

    std::string dmgLabel = "-" + std::to_string(res.damageDealt);
    sf::Color dmgColor = sf::Color(248, 250, 252);
    unsigned int fontSize = 30;

    if (res.wasBlocked) {
        dmgLabel = "BLOCKED " + dmgLabel;
        dmgColor = sf::Color(147, 197, 253);
        fontSize = 24;
    } else if (res.wasCritical) {
        dmgLabel = "CRIT " + dmgLabel + "!";
        dmgColor = sf::Color(251, 146, 60);
        fontSize = 36;
        m_battleVis.critBannerTimer = 1.6f;
    } else if (res.elementalAdvantage) {
        dmgColor = getElementColor(res.effectElement);
        fontSize = 33;
    }

    spawnFloatingText({targetPos.x, targetPos.y - 80.0f}, dmgLabel, dmgColor, fontSize);

    if (res.elementalAdvantage) {
        m_battleVis.advantageTimer = 1.9f;
    }
}

void UIManager::updateBattleEffects(float dt, const BattleSystem* battle) {
    // Smooth spring return for attack lunges
    m_battleVis.playerXOffset *= std::max(0.0f, 1.0f - dt * 8.5f);
    m_battleVis.enemyXOffset *= std::max(0.0f, 1.0f - dt * 8.5f);
    m_battleVis.playerHitFlash = std::max(0.0f, m_battleVis.playerHitFlash - dt);
    m_battleVis.enemyHitFlash = std::max(0.0f, m_battleVis.enemyHitFlash - dt);
    m_battleVis.screenShake = std::max(0.0f, m_battleVis.screenShake - dt * 28.0f);
    m_battleVis.bannerTimer = std::max(0.0f, m_battleVis.bannerTimer - dt);
    m_battleVis.advantageTimer = std::max(0.0f, m_battleVis.advantageTimer - dt);
    m_battleVis.critBannerTimer = std::max(0.0f, m_battleVis.critBannerTimer - dt);

    if (battle) {
        const float barSpeed = std::min(1.0f, dt * 10.0f);
        if (const auto* p = battle->getPlayer()) {
            m_battleVis.displayedPlayerHp += (static_cast<float>(p->getHp()) - m_battleVis.displayedPlayerHp) * barSpeed;
            m_battleVis.displayedPlayerMana += (static_cast<float>(p->getMana()) - m_battleVis.displayedPlayerMana) * barSpeed;
            m_battleVis.displayedPlayerStamina += (static_cast<float>(p->getStamina()) - m_battleVis.displayedPlayerStamina) * barSpeed;
        }
        if (const auto* e = battle->getEnemy()) {
            m_battleVis.displayedEnemyHp += (static_cast<float>(e->getHp()) - m_battleVis.displayedEnemyHp) * barSpeed;
        }
    }

    for (auto it = m_floatingNumbers.begin(); it != m_floatingNumbers.end();) {
        it->life += dt;
        it->pos += it->vel * dt;
        it->vel.y *= std::max(0.0f, 1.0f - dt * 1.4f);
        if (it->life >= it->maxLife) {
            it = m_floatingNumbers.erase(it);
        } else {
            ++it;
        }
    }

    for (auto it = m_battleParticles.begin(); it != m_battleParticles.end();) {
        it->life += dt;
        it->pos += it->vel * dt;
        it->vel.y += 220.0f * dt;
        if (it->life >= it->maxLife) {
            it = m_battleParticles.erase(it);
        } else {
            ++it;
        }
    }

    for (auto it = m_lightningBolts.begin(); it != m_lightningBolts.end();) {
        it->life += dt;
        if (it->life >= it->maxLife) {
            it = m_lightningBolts.erase(it);
        } else {
            ++it;
        }
    }

    for (auto it = m_shockwaves.begin(); it != m_shockwaves.end();) {
        it->life += dt;
        if (it->life >= it->maxLife) {
            it = m_shockwaves.erase(it);
        } else {
            ++it;
        }
    }
}

void UIManager::update(float dt, sf::Vector2f mousePos, ScreenState state, int selectedHeroIndex, const BattleSystem* battle) {
    m_elapsedTime += dt;
    m_screenTransitionAlpha = std::max(0.0f, m_screenTransitionAlpha - dt * 620.0f);
    updateParticles(dt);

    const float speed = 9.0f;
    auto animateButton = [&](UIButton& btn, bool hovered) {
        const float target = (btn.enabled && hovered) ? 1.0f : 0.0f;
        btn.hoverProgress += (target - btn.hoverProgress) * std::min(1.0f, dt * speed);
    };

    if (state == ScreenState::MainMenu) {
        for (auto& btn : m_mainMenuButtons) {
            animateButton(btn, btn.contains(mousePos));
        }
    } else if (state == ScreenState::CharacterSelect) {
        for (std::size_t i = 0; i < m_heroCards.size(); ++i) {
            auto& card = m_heroCards[i];
            const bool isSelected = (static_cast<int>(i) == selectedHeroIndex);
            const bool hovered = card.cardRect.contains(mousePos);
            const float target = hovered ? 1.0f : 0.0f;
            card.hoverProgress += (target - card.hoverProgress) * std::min(1.0f, dt * speed);
            card.selectButton.selected = isSelected;
            card.selectButton.label = isSelected ? "SELECTED" : "SELECT";
            animateButton(card.selectButton, card.selectButton.contains(mousePos) || hovered);
        }
        animateButton(m_beginBattleButton, m_beginBattleButton.contains(mousePos));
        animateButton(m_backToMenuButton, m_backToMenuButton.contains(mousePos));
    } else if (state == ScreenState::Battle && battle) {
        updateBattleEffects(dt, battle);

        const auto* player = battle->getPlayer();
        const bool turnReady = battle->isPlayerTurnReady();
        if (player) {
            m_battleButtons[0].enabled = turnReady;
            m_battleButtons[0].subLabel = "Standard  •  +12 STA";

            m_battleButtons[1].enabled = turnReady && player->canUseHeavyAttack();
            m_battleButtons[1].subLabel = (player->getHeavyCooldown() > 0)
                ? ("Cooldown: " + std::to_string(player->getHeavyCooldown()) + "t")
                : (std::to_string(Character::HEAVY_STAMINA_COST) + " Stamina");

            m_battleButtons[2].enabled = turnReady && player->canUseSpecial();
            m_battleButtons[2].label = player->getSpecialName();
            m_battleButtons[2].accentColor = getElementColor(player->getElement());
            m_battleButtons[2].subLabel = (player->getSpecialCooldown() > 0)
                ? ("Cooldown: " + std::to_string(player->getSpecialCooldown()) + "t")
                : (std::to_string(player->getSpecialManaCost()) + " Mana");

            m_battleButtons[3].enabled = turnReady;
            m_battleButtons[3].subLabel = "Guard  •  +15 MP";

            const int potions = battle->getInventory().getPotionCount();
            m_battleButtons[4].enabled = turnReady && potions > 0 && player->getHp() < player->getMaxHp();
            m_battleButtons[4].label = "POTION (" + std::to_string(potions) + ")";
            m_battleButtons[4].subLabel = (potions > 0) ? "Restore HP" : "Empty";
        }

        for (auto& btn : m_battleButtons) {
            animateButton(btn, btn.contains(mousePos));
        }
    } else if (state == ScreenState::StoryCamp) {
        m_overlayFade = std::min(1.0f, m_overlayFade + dt * 2.8f);
        for (auto& btn : m_campUpgradeButtons) {
            animateButton(btn, btn.contains(mousePos));
        }
        animateButton(m_campNextButton, m_campNextButton.contains(mousePos));
    } else if (state == ScreenState::WaveCleared) {
        m_overlayFade = std::min(1.0f, m_overlayFade + dt * 2.8f);
        animateButton(m_campNextButton, m_campNextButton.contains(mousePos));
    } else if (state == ScreenState::Victory || state == ScreenState::Defeat) {
        m_overlayFade = std::min(1.0f, m_overlayFade + dt * 2.2f);
        for (auto& btn : m_endScreenButtons) {
            animateButton(btn, btn.contains(mousePos));
        }
    }
}

int UIManager::hitTestMainMenu(sf::Vector2f mousePos) const {
    for (std::size_t i = 0; i < m_mainMenuButtons.size(); ++i) {
        if (m_mainMenuButtons[i].contains(mousePos)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int UIManager::hitTestCharacterSelectCard(sf::Vector2f mousePos) const {
    for (std::size_t i = 0; i < m_heroCards.size(); ++i) {
        if (m_heroCards[i].cardRect.contains(mousePos) ||
            m_heroCards[i].selectButton.contains(mousePos)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int UIManager::hitTestCharacterSelectNav(sf::Vector2f mousePos) const {
    if (m_beginBattleButton.contains(mousePos)) return 0;
    if (m_backToMenuButton.contains(mousePos)) return 1;
    return -1;
}

int UIManager::hitTestBattleAction(sf::Vector2f mousePos) const {
    for (std::size_t i = 0; i < m_battleButtons.size(); ++i) {
        if (m_battleButtons[i].contains(mousePos)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int UIManager::hitTestOverlayButton(sf::Vector2f mousePos, ScreenState state) const {
    if (state == ScreenState::StoryCamp) {
        for (std::size_t i = 0; i < m_campUpgradeButtons.size(); ++i) {
            if (m_campUpgradeButtons[i].contains(mousePos)) {
                return static_cast<int>(i);
            }
        }
        if (m_campNextButton.contains(mousePos)) {
            return 3;
        }
    } else if (state == ScreenState::WaveCleared) {
        if (m_campNextButton.contains(mousePos)) {
            return 3;
        }
    } else if (state == ScreenState::Victory || state == ScreenState::Defeat) {
        for (std::size_t i = 0; i < m_endScreenButtons.size(); ++i) {
            if (m_endScreenButtons[i].contains(mousePos)) {
                return static_cast<int>(i);
            }
        }
    }
    return -1;
}

void UIManager::drawBackground(sf::RenderTarget& target, const std::string& bgKey, float dimAlpha, float zoomAmount) const {
    sf::RectangleShape baseFill({LOGICAL_WIDTH, LOGICAL_HEIGHT});
    baseFill.setFillColor(sf::Color(7, 10, 20));
    target.draw(baseFill);

    const sf::Texture* bgTex = getTexture(bgKey);
    if (!bgTex) {
        bgTex = getTexture("menu_bg");
    }

    if (bgTex) {
        sf::Sprite bg(*bgTex);
        const sf::Vector2u sz = bgTex->getSize();
        const float scaleX = LOGICAL_WIDTH / static_cast<float>(sz.x);
        const float scaleY = LOGICAL_HEIGHT / static_cast<float>(sz.y);
        const float baseScale = std::max(scaleX, scaleY) * zoomAmount;
        bg.setOrigin({static_cast<float>(sz.x) * 0.5f, static_cast<float>(sz.y) * 0.5f});
        bg.setPosition({LOGICAL_WIDTH * 0.5f, LOGICAL_HEIGHT * 0.5f});
        bg.setScale({baseScale, baseScale});
        target.draw(bg);
    }

    if (dimAlpha > 0.5f) {
        sf::RectangleShape overlay({LOGICAL_WIDTH, LOGICAL_HEIGHT});
        overlay.setFillColor(sf::Color(7, 10, 22, static_cast<std::uint8_t>(std::clamp(dimAlpha, 0.0f, 255.0f))));
        target.draw(overlay);
    }

    sf::VertexArray grad(sf::PrimitiveType::Triangles, 12);
    grad[0] = {{0.f, 0.f}, sf::Color(5, 7, 16, 185)};
    grad[1] = {{LOGICAL_WIDTH, 0.f}, sf::Color(5, 7, 16, 185)};
    grad[2] = {{LOGICAL_WIDTH, 160.f}, sf::Color(5, 7, 16, 0)};
    grad[3] = {{0.f, 0.f}, sf::Color(5, 7, 16, 185)};
    grad[4] = {{LOGICAL_WIDTH, 160.f}, sf::Color(5, 7, 16, 0)};
    grad[5] = {{0.f, 160.f}, sf::Color(5, 7, 16, 0)};

    grad[6] = {{0.f, 540.f}, sf::Color(5, 7, 16, 0)};
    grad[7] = {{LOGICAL_WIDTH, 540.f}, sf::Color(5, 7, 16, 0)};
    grad[8] = {{LOGICAL_WIDTH, LOGICAL_HEIGHT}, sf::Color(5, 7, 16, 225)};
    grad[9] = {{0.f, 540.f}, sf::Color(5, 7, 16, 0)};
    grad[10] = {{LOGICAL_WIDTH, LOGICAL_HEIGHT}, sf::Color(5, 7, 16, 225)};
    grad[11] = {{0.f, LOGICAL_HEIGHT}, sf::Color(5, 7, 16, 225)};
    target.draw(grad);
}

void UIManager::drawGlowCircle(sf::RenderTarget& target,
                               sf::Vector2f center,
                               float radius,
                               sf::Color color) const {
    if (m_glowTexture.getSize().x > 0) {
        sf::Sprite glow(m_glowTexture);
        const float sz = static_cast<float>(m_glowTexture.getSize().x);
        glow.setOrigin({sz * 0.5f, sz * 0.5f});
        glow.setPosition(center);
        const float scale = (radius * 2.0f) / sz;
        glow.setScale({scale, scale});
        glow.setColor(color);
        target.draw(glow, sf::BlendAdd);
    }
}

void UIManager::drawAmbientParticles(sf::RenderTarget& target) const {
    for (const auto& p : m_particles) {
        const float phase = p.life / p.maxLife;
        const float fade = std::sin(std::clamp(phase, 0.0f, 1.0f) * 3.14159265f);
        const std::uint8_t a = static_cast<std::uint8_t>(std::clamp(p.alpha * fade, 0.0f, 255.0f));

        sf::CircleShape glow(p.radius * 2.4f, 12);
        glow.setOrigin({p.radius * 2.4f, p.radius * 2.4f});
        glow.setPosition(p.pos);
        glow.setFillColor(sf::Color(p.color.r, p.color.g, p.color.b, static_cast<std::uint8_t>(a / 4)));
        target.draw(glow);

        sf::CircleShape core(p.radius, 12);
        core.setOrigin({p.radius, p.radius});
        core.setPosition(p.pos);
        core.setFillColor(sf::Color(p.color.r, p.color.g, p.color.b, a));
        target.draw(core);
    }
}

void UIManager::drawProgressBar(sf::RenderTarget& target,
                                sf::Vector2f pos,
                                sf::Vector2f size,
                                float ratio,
                                sf::Color fillColor,
                                sf::Color trackColor) const {
    const float clamped = std::clamp(ratio, 0.0f, 1.0f);
    sf::RectangleShape track(size);
    track.setPosition(pos);
    track.setFillColor(trackColor);
    track.setOutlineColor(sf::Color(55, 68, 108, 200));
    track.setOutlineThickness(1.2f);
    target.draw(track);

    if (clamped > 0.0f) {
        sf::RectangleShape fill({std::max(2.0f, size.x * clamped), size.y});
        fill.setPosition(pos);
        fill.setFillColor(fillColor);
        target.draw(fill);

        // Glossy upper highlight
        sf::RectangleShape gloss({std::max(2.0f, size.x * clamped), std::max(2.0f, size.y * 0.35f)});
        gloss.setPosition(pos);
        gloss.setFillColor(sf::Color(255, 255, 255, 45));
        target.draw(gloss);
    }
}

void UIManager::drawCenteredText(sf::RenderTarget& target,
                                 const sf::Font& font,
                                 const std::string& str,
                                 unsigned int size,
                                 sf::Vector2f center,
                                 sf::Color color,
                                 bool withShadow) const {
    const sf::String uStr = sf::String::fromUtf8(str.begin(), str.end());
    if (withShadow) {
        sf::Text shadow(font, uStr, size);
        const sf::FloatRect sb = shadow.getLocalBounds();
        shadow.setOrigin({sb.position.x + sb.size.x * 0.5f, sb.position.y + sb.size.y * 0.5f});
        shadow.setPosition({center.x + 2.0f, center.y + 2.0f});
        shadow.setFillColor(sf::Color(4, 6, 14, 215));
        target.draw(shadow);
    }

    sf::Text text(font, uStr, size);
    const sf::FloatRect b = text.getLocalBounds();
    text.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
    text.setPosition(center);
    text.setFillColor(color);
    target.draw(text);
}

void UIManager::drawLeftText(sf::RenderTarget& target,
                             const sf::Font& font,
                             const std::string& str,
                             unsigned int size,
                             sf::Vector2f pos,
                             sf::Color color,
                             bool withShadow) const {
    const sf::String uStr = sf::String::fromUtf8(str.begin(), str.end());
    if (withShadow) {
        sf::Text shadow(font, uStr, size);
        shadow.setPosition({pos.x + 1.5f, pos.y + 1.5f});
        shadow.setFillColor(sf::Color(4, 6, 14, 210));
        target.draw(shadow);
    }
    sf::Text text(font, uStr, size);
    text.setPosition(pos);
    text.setFillColor(color);
    target.draw(text);
}

void UIManager::drawStyledButton(sf::RenderTarget& target, const UIButton& btn, float fontSize) const {
    const float h = btn.enabled ? btn.hoverProgress : 0.0f;
    const float lift = -2.5f * h;
    const sf::Vector2f pos{btn.bounds.position.x, btn.bounds.position.y + lift};
    const sf::Vector2f size = btn.bounds.size;

    if ((h > 0.02f || btn.selected) && btn.enabled) {
        const float intensity = std::max(h, btn.selected ? 0.75f : 0.0f);
        sf::RectangleShape outerGlow({size.x + 12.0f, size.y + 12.0f});
        outerGlow.setPosition({pos.x - 6.0f, pos.y - 6.0f});
        outerGlow.setFillColor(sf::Color(btn.accentColor.r, btn.accentColor.g, btn.accentColor.b,
                                         static_cast<std::uint8_t>(42.0f * intensity)));
        target.draw(outerGlow);
    }

    sf::Color baseBg = btn.enabled ? sf::Color(15, 20, 42, 234) : sf::Color(12, 15, 30, 185);
    sf::Color hoverBg = btn.enabled
        ? lerpColor(baseBg, sf::Color(btn.accentColor.r / 3 + 18, btn.accentColor.g / 3 + 22, btn.accentColor.b / 3 + 38, 245),
                    btn.selected ? 0.85f : h)
        : baseBg;

    sf::RectangleShape body(size);
    body.setPosition(pos);
    body.setFillColor(hoverBg);
    const sf::Color baseBorder = btn.enabled ? sf::Color(52, 66, 110, 210) : sf::Color(35, 42, 68, 140);
    body.setOutlineColor(btn.enabled
        ? lerpColor(baseBorder, btn.accentColor, btn.selected ? 1.0f : h)
        : baseBorder);
    body.setOutlineThickness(btn.selected ? 2.5f : (1.5f + h * 0.8f));
    target.draw(body);

    sf::RectangleShape topEdge({size.x - 4.0f, 2.0f});
    topEdge.setPosition({pos.x + 2.0f, pos.y + 2.0f});
    topEdge.setFillColor(sf::Color(255, 255, 255, btn.enabled ? static_cast<std::uint8_t>(22.0f + 42.0f * h) : 10));
    target.draw(topEdge);

    const sf::Color textColor = btn.enabled
        ? lerpColor(sf::Color(226, 232, 240), sf::Color(255, 255, 255), h)
        : sf::Color(102, 114, 138);

    const float textY = btn.subLabel.empty()
        ? (pos.y + size.y * 0.5f)
        : (pos.y + size.y * 0.36f);

    drawCenteredText(target, m_uiBoldFont, btn.label, static_cast<unsigned int>(fontSize),
                     {pos.x + size.x * 0.5f, textY}, textColor, true);

    if (!btn.subLabel.empty()) {
        drawCenteredText(target, m_uiFont, btn.subLabel, 12,
                         {pos.x + size.x * 0.5f, pos.y + size.y * 0.72f},
                         btn.enabled ? sf::Color(168, 180, 206) : sf::Color(92, 102, 125), false);
    }
}

void UIManager::renderMainMenu(sf::RenderTarget& target, int bestSurvivalWave) {
    const float zoom = 1.02f + 0.015f * std::sin(m_elapsedTime * 0.35f);
    drawBackground(target, "menu_bg", 96.0f, zoom);

    drawGlowCircle(target, {LOGICAL_WIDTH * 0.5f, 205.0f}, 240.0f, sf::Color(139, 92, 246, 95));
    drawGlowCircle(target, {LOGICAL_WIDTH * 0.5f, 245.0f}, 170.0f, sf::Color(56, 189, 248, 65));
    drawAmbientParticles(target);

    drawCenteredText(target, m_displayFont, "ELEMENTAL LEGENDS", 64,
                     {LOGICAL_WIDTH * 0.5f, 182.0f}, sf::Color(245, 247, 255), true);

    const float lineW = 360.0f;
    sf::RectangleShape ruleLeft({lineW * 0.5f - 18.0f, 1.5f});
    ruleLeft.setPosition({LOGICAL_WIDTH * 0.5f - lineW * 0.5f, 236.0f});
    ruleLeft.setFillColor(sf::Color(139, 92, 246, 165));
    target.draw(ruleLeft);

    sf::RectangleShape ruleRight({lineW * 0.5f - 18.0f, 1.5f});
    ruleRight.setPosition({LOGICAL_WIDTH * 0.5f + 18.0f, 236.0f});
    ruleRight.setFillColor(sf::Color(139, 92, 246, 165));
    target.draw(ruleRight);

    sf::CircleShape diamond(6.0f, 4);
    diamond.setOrigin({6.0f, 6.0f});
    diamond.setPosition({LOGICAL_WIDTH * 0.5f, 236.5f});
    diamond.setFillColor(sf::Color(249, 115, 22));
    target.draw(diamond);

    drawCenteredText(target, m_displayFont, "Choose Your Destiny", 23,
                     {LOGICAL_WIDTH * 0.5f, 274.0f}, sf::Color(196, 206, 232), true);

    for (const auto& btn : m_mainMenuButtons) {
        drawStyledButton(target, btn, 20.0f);
    }

    if (bestSurvivalWave > 0) {
        drawCenteredText(target, m_uiFont,
                         "Highest Survival Wave: " + std::to_string(bestSurvivalWave),
                         14,
                         {LOGICAL_WIDTH * 0.5f, 610.0f},
                         sf::Color(148, 163, 184),
                         true);
    }
}

void UIManager::renderCharacterSelect(sf::RenderTarget& target,
                                      GameMode mode,
                                      int selectedHeroIndex) {
    drawBackground(target, "menu_bg", 188.0f, 1.03f);
    drawAmbientParticles(target);

    drawStyledButton(target, m_backToMenuButton, 15.0f);

    const std::string modeLabel = (mode == GameMode::Story) ? "STORY MODE" : "SURVIVAL MODE";
    const sf::Color modeColor = (mode == GameMode::Story)
        ? sf::Color(168, 85, 247)
        : sf::Color(56, 189, 248);

    drawCenteredText(target, m_uiBoldFont, modeLabel, 13,
                     {LOGICAL_WIDTH * 0.5f, 34.0f}, modeColor, true);
    drawCenteredText(target, m_displayFont, "SELECT YOUR HERO", 36,
                     {LOGICAL_WIDTH * 0.5f, 68.0f}, sf::Color(244, 246, 255), true);

    for (std::size_t i = 0; i < m_heroCards.size(); ++i) {
        const auto& card = m_heroCards[i];
        const auto& hero = *card.prototype;
        const bool isSelected = (static_cast<int>(i) == selectedHeroIndex);
        const sf::Color elemColor = getElementColor(hero.getElement());
        const float lift = isSelected ? -6.0f : (-3.0f * card.hoverProgress);

        const sf::Vector2f pos{card.cardRect.position.x, card.cardRect.position.y + lift};
        const sf::Vector2f size = card.cardRect.size;

        if (isSelected) {
            sf::RectangleShape aura({size.x + 16.0f, size.y + 16.0f});
            aura.setPosition({pos.x - 8.0f, pos.y - 8.0f});
            aura.setFillColor(sf::Color(elemColor.r, elemColor.g, elemColor.b, 38));
            target.draw(aura);
        }

        sf::RectangleShape panel(size);
        panel.setPosition(pos);
        panel.setFillColor(isSelected ? sf::Color(18, 24, 48, 245) : sf::Color(13, 17, 36, 232));
        panel.setOutlineColor(isSelected
            ? elemColor
            : lerpColor(sf::Color(44, 56, 92), elemColor, card.hoverProgress * 0.7f));
        panel.setOutlineThickness(isSelected ? 2.8f : 1.5f);
        target.draw(panel);

        sf::RectangleShape topBar({size.x, 4.0f});
        topBar.setPosition(pos);
        topBar.setFillColor(elemColor);
        target.draw(topBar);

        const sf::Vector2f portraitCenter{pos.x + size.x * 0.5f, pos.y + 124.0f};
        drawGlowCircle(target, portraitCenter, isSelected ? 105.0f : 86.0f,
                       sf::Color(elemColor.r, elemColor.g, elemColor.b, isSelected ? 125 : 68));

        if (const sf::Texture* spriteTex = getTexture(hero.getSpriteKey())) {
            sf::Sprite sprite(*spriteTex);
            const sf::Vector2u tsz = spriteTex->getSize();
            const float maxDrawW = size.x - 36.0f;
            const float maxDrawH = 195.0f;
            const float scale = std::min(maxDrawW / static_cast<float>(tsz.x),
                                         maxDrawH / static_cast<float>(tsz.y));
            const float idleBob = isSelected ? std::sin(m_elapsedTime * 3.0f) * 3.0f : 0.0f;
            sprite.setOrigin({static_cast<float>(tsz.x) * 0.5f, static_cast<float>(tsz.y) * 0.5f});
            sprite.setPosition({portraitCenter.x, portraitCenter.y + idleBob});
            sprite.setScale({scale, scale});
            target.draw(sprite);
        }

        drawCenteredText(target, m_displayFont, hero.getName(), 23,
                         {pos.x + size.x * 0.5f, pos.y + 244.0f}, sf::Color(246, 248, 255), true);

        const std::string roleLine = hero.getRoleName() + "  •  " + elementToString(hero.getElement());
        drawCenteredText(target, m_uiBoldFont, roleLine, 13,
                         {pos.x + size.x * 0.5f, pos.y + 271.0f}, elemColor, false);

        const float hpW = 140.0f;
        const float hpX = pos.x + (size.x - hpW) * 0.5f;
        const float hpY = pos.y + 286.0f;
        drawProgressBar(target, {hpX, hpY}, {hpW, 8.0f},
                        static_cast<float>(hero.getMaxHp()) / 170.0f,
                        sf::Color(225, 68, 92));

        drawCenteredText(target, m_uiBoldFont, "HP " + std::to_string(hero.getMaxHp()), 12,
                         {pos.x + size.x * 0.5f, hpY + 19.0f}, sf::Color(203, 213, 225), false);

        drawCenteredText(target, m_uiBoldFont, hero.getSpecialName(), 13,
                         {pos.x + size.x * 0.5f, pos.y + 328.0f}, sf::Color(249, 171, 102), false);

        const auto lines = wrapText(m_uiFont, hero.getSpecialDescription(), 12, size.x - 34.0f);
        for (std::size_t li = 0; li < std::min<std::size_t>(lines.size(), 2); ++li) {
            drawCenteredText(target, m_uiFont, lines[li], 12,
                             {pos.x + size.x * 0.5f, pos.y + 347.0f + static_cast<float>(li) * 16.0f},
                             sf::Color(168, 180, 206), false);
        }

        UIButton cardBtn = card.selectButton;
        cardBtn.bounds.position.y += lift;
        drawStyledButton(target, cardBtn, 15.0f);
    }

    drawStyledButton(target, m_beginBattleButton, 19.0f);
}

void UIManager::renderBattle(sf::RenderTarget& target,
                             const BattleSystem& battle,
                             GameMode mode,
                             int stageOrWave,
                             int totalStoryStages) {
    const auto* player = battle.getPlayer();
    const auto* enemy = battle.getEnemy();
    if (!player || !enemy) return;

    // Subtle screen shake offset via temporary view offset
    sf::View originalView = target.getView();
    if (m_battleVis.screenShake > 0.2f) {
        sf::View shaken = originalView;
        shaken.move({randRange(-m_battleVis.screenShake, m_battleVis.screenShake),
                     randRange(-m_battleVis.screenShake * 0.6f, m_battleVis.screenShake * 0.6f)});
        target.setView(shaken);
    }

    drawBackground(target, "arena_bg", 26.0f, 1.0f);
    drawAmbientParticles(target);

    const sf::Color playerElemColor = getElementColor(player->getElement());
    const sf::Color enemyElemColor = getElementColor(enemy->getElement());

    // TOP HUD: Player & Enemy Plates
    auto drawTopUnitBar = [&](sf::Vector2f pos, const Character& unit, float dispHp, bool alignRight) {
        const float boxW = 456.0f;
        const float boxH = 74.0f;
        const sf::Color elemCol = getElementColor(unit.getElement());

        sf::RectangleShape panel({boxW, boxH});
        panel.setPosition(pos);
        panel.setFillColor(sf::Color(11, 15, 32, 218));
        panel.setOutlineColor(sf::Color(48, 60, 102, 220));
        panel.setOutlineThickness(1.6f);
        target.draw(panel);

        sf::RectangleShape accent({boxW, 3.0f});
        accent.setPosition(pos);
        accent.setFillColor(elemCol);
        target.draw(accent);

        std::string title = unit.getName();
        if (!alignRight && unit.getLevel() > 1) {
            title += "  Lv." + std::to_string(unit.getLevel());
        }
        const unsigned int titleSize = (title.size() > 20) ? 17 : 19;
        drawLeftText(target, m_displayFont, title, titleSize, {pos.x + 16.0f, pos.y + 11.0f},
                     sf::Color(244, 247, 255), true);

        // Element & status tag on top-right of nameplate
        std::string tag = elementToString(unit.getElement());
        sf::Color tagColor = elemCol;
        if (alignRight) {
            if (const auto* boss = dynamic_cast<const Boss*>(&unit)) {
                tag = boss->getPhaseName();
                tagColor = (boss->getPhase() == 3) ? sf::Color(248, 113, 113) : sf::Color(192, 132, 252);
            }
        }
        const sf::String uTag = sf::String::fromUtf8(tag.begin(), tag.end());
        sf::Text tagTxt(m_uiBoldFont, uTag, 12);
        const sf::FloatRect tb = tagTxt.getLocalBounds();
        tagTxt.setPosition({pos.x + boxW - tb.size.x - 16.0f, pos.y + 14.0f});
        tagTxt.setFillColor(tagColor);
        target.draw(tagTxt);

        const float hpRatio = dispHp / static_cast<float>(std::max(1, unit.getMaxHp()));
        drawProgressBar(target, {pos.x + 16.0f, pos.y + 42.0f}, {boxW - 32.0f, 16.0f},
                        hpRatio, sf::Color(225, 68, 92));

        const std::string hpText = std::to_string(unit.getHp()) + " / " + std::to_string(unit.getMaxHp());
        drawCenteredText(target, m_uiBoldFont, hpText, 12,
                         {pos.x + boxW * 0.5f, pos.y + 50.0f}, sf::Color(255, 255, 255), true);
    };

    drawTopUnitBar({32.0f, 18.0f}, *player, m_battleVis.displayedPlayerHp, false);
    drawTopUnitBar({LOGICAL_WIDTH - 488.0f, 18.0f}, *enemy, m_battleVis.displayedEnemyHp, true);

    // Center Stage/Wave pill
    const std::string modeHeader = (mode == GameMode::Story)
        ? ("STAGE " + std::to_string(stageOrWave + 1) + " / " + std::to_string(totalStoryStages))
        : ("SURVIVAL WAVE " + std::to_string(stageOrWave));

    sf::RectangleShape centerPill({210.0f, 44.0f});
    centerPill.setPosition({(LOGICAL_WIDTH - 210.0f) * 0.5f, 22.0f});
    centerPill.setFillColor(sf::Color(13, 17, 36, 224));
    centerPill.setOutlineColor(sf::Color(92, 74, 168, 200));
    centerPill.setOutlineThickness(1.5f);
    target.draw(centerPill);

    drawCenteredText(target, m_uiBoldFont, modeHeader, 13,
                     {LOGICAL_WIDTH * 0.5f, 36.0f}, sf::Color(196, 181, 253), false);
    drawCenteredText(target, m_uiFont, "Turn " + std::to_string(battle.getTurnNumber()), 12,
                     {LOGICAL_WIDTH * 0.5f, 54.0f}, sf::Color(148, 163, 184), false);

    // Character positions & ground shadows
    const float playerBob = std::sin(m_elapsedTime * 2.4f) * 4.5f;
    const float enemyBob = std::cos(m_elapsedTime * 2.1f) * 4.5f;
    const sf::Vector2f playerPos{315.0f + m_battleVis.playerXOffset, 348.0f + playerBob};
    const sf::Vector2f enemyPos{965.0f + m_battleVis.enemyXOffset, 336.0f + enemyBob};

    auto drawGroundShadow = [&](float cx, float cy, float rx, sf::Color glowCol) {
        drawGlowCircle(target, {cx, cy - 20.0f}, rx * 1.15f, glowCol);
        sf::CircleShape shadow(rx, 40);
        shadow.setOrigin({rx, rx});
        shadow.setPosition({cx, cy});
        shadow.setScale({1.0f, 0.25f});
        shadow.setFillColor(sf::Color(4, 5, 12, 165));
        target.draw(shadow);
    };

    drawGroundShadow(playerPos.x, 474.0f, 118.0f, sf::Color(playerElemColor.r, playerElemColor.g, playerElemColor.b, 80));
    drawGroundShadow(enemyPos.x, 474.0f, 128.0f, sf::Color(enemyElemColor.r, enemyElemColor.g, enemyElemColor.b, 85));

    // Boss phase aura escalation
    if (const auto* boss = dynamic_cast<const Boss*>(enemy)) {
        const int phase = boss->getPhase();
        if (phase >= 2) {
            const float pulse = 1.0f + 0.12f * std::sin(m_elapsedTime * (phase == 3 ? 6.0f : 3.2f));
            const sf::Color auraCol = (phase == 3)
                ? sf::Color(220, 38, 38, 105)
                : sf::Color(168, 85, 247, 95);
            drawGlowCircle(target, enemyPos, 185.0f * pulse, auraCol);
        }
    }

    // Draw Player Sprite
    if (const sf::Texture* pTex = getTexture(player->getSpriteKey())) {
        sf::Sprite spr(*pTex);
        const sf::Vector2u tsz = pTex->getSize();
        const float maxH = 262.0f;
        const float maxW = 290.0f;
        const float scale = std::min(maxW / static_cast<float>(tsz.x), maxH / static_cast<float>(tsz.y));
        const float breath = 1.0f + 0.012f * std::sin(m_elapsedTime * 2.4f);
        spr.setOrigin({static_cast<float>(tsz.x) * 0.5f, static_cast<float>(tsz.y) * 0.5f});
        spr.setPosition(playerPos);
        spr.setScale({scale, scale * breath});
        if (!player->isAlive()) {
            spr.setColor(sf::Color(150, 90, 95, 110));
        } else if (m_battleVis.playerHitFlash > 0.0f) {
            spr.setColor(sf::Color(255, 120, 120, 255));
        }
        target.draw(spr);
    }

    // Defend Barrier Ring if guarding
    if (player->isDefending()) {
        sf::CircleShape shield(125.0f, 48);
        shield.setOrigin({125.0f, 125.0f});
        shield.setPosition(playerPos);
        shield.setFillColor(sf::Color(56, 189, 248, 28));
        shield.setOutlineColor(sf::Color(96, 165, 250, 175));
        shield.setOutlineThickness(3.0f);
        target.draw(shield);
    }

    // Draw Enemy Sprite
    if (const sf::Texture* eTex = getTexture(enemy->getSpriteKey())) {
        sf::Sprite spr(*eTex);
        const sf::Vector2u tsz = eTex->getSize();
        const bool isBoss = (dynamic_cast<const Boss*>(enemy) != nullptr);
        const float maxH = isBoss ? 292.0f : 268.0f;
        const float maxW = isBoss ? 330.0f : 310.0f;
        const float scale = std::min(maxW / static_cast<float>(tsz.x), maxH / static_cast<float>(tsz.y));
        const float breath = 1.0f + 0.012f * std::cos(m_elapsedTime * 2.1f);
        spr.setOrigin({static_cast<float>(tsz.x) * 0.5f, static_cast<float>(tsz.y) * 0.5f});
        spr.setPosition(enemyPos);
        spr.setScale({scale, scale * breath});

        if (!enemy->isAlive()) {
            spr.setColor(sf::Color(130, 130, 155, 95));
        } else if (m_battleVis.enemyHitFlash > 0.0f) {
            spr.setColor(sf::Color(255, 130, 130, 255));
        } else if (enemy->isFrozen()) {
            spr.setColor(sf::Color(135, 215, 255, 255));
        } else if (enemy->isBurned()) {
            spr.setColor(sf::Color(255, 195, 155, 255));
        }
        target.draw(spr);
    }

    if (enemy->isDefending()) {
        sf::CircleShape shield(128.0f, 48);
        shield.setOrigin({128.0f, 128.0f});
        shield.setPosition(enemyPos);
        shield.setFillColor(sf::Color(96, 165, 250, 22));
        shield.setOutlineColor(sf::Color(147, 197, 253, 160));
        shield.setOutlineThickness(3.0f);
        target.draw(shield);
    }

    // Enemy Status Chips right beneath enemy feet if active (Frozen/Stunned/Burned)
    if (enemy->isFrozen() || enemy->isStunned() || enemy->isBurned()) {
        std::string st;
        sf::Color stCol(125, 211, 252);
        if (enemy->isFrozen()) { st = "FROZEN"; stCol = sf::Color(125, 211, 252); }
        else if (enemy->isStunned()) { st = "STUNNED"; stCol = sf::Color(251, 191, 36); }
        else { st = "BURNED"; stCol = sf::Color(251, 146, 60); }
        drawCenteredText(target, m_uiBoldFont, st, 13, {enemyPos.x, 492.0f}, stCol, true);
    }

    // Resource Bars strictly BELOW the player's character (HP, Mana, Stamina)
    const float resPanelX = 128.0f;
    const float resPanelY = 496.0f;
    const float resPanelW = 374.0f;
    const float resPanelH = 104.0f;

    sf::RectangleShape resPanel({resPanelW, resPanelH});
    resPanel.setPosition({resPanelX, resPanelY});
    resPanel.setFillColor(sf::Color(10, 14, 30, 224));
    resPanel.setOutlineColor(sf::Color(48, 60, 102, 210));
    resPanel.setOutlineThickness(1.4f);
    target.draw(resPanel);

    auto drawResRow = [&](float rowY, const std::string& label, int cur, int mx, float disp, sf::Color col) {
        drawLeftText(target, m_uiBoldFont, label, 12, {resPanelX + 14.0f, rowY - 2.0f}, sf::Color(203, 213, 225), false);
        drawProgressBar(target, {resPanelX + 94.0f, rowY}, {198.0f, 13.0f},
                        disp / static_cast<float>(std::max(1, mx)), col);
        drawLeftText(target, m_uiBoldFont, std::to_string(cur) + "/" + std::to_string(mx), 12,
                     {resPanelX + 302.0f, rowY - 2.0f}, sf::Color(226, 232, 240), false);
    };

    drawResRow(resPanelY + 14.0f, "HP", player->getHp(), player->getMaxHp(), m_battleVis.displayedPlayerHp, sf::Color(225, 68, 92));
    drawResRow(resPanelY + 44.0f, "MANA", player->getMana(), player->getMaxMana(), m_battleVis.displayedPlayerMana, sf::Color(56, 189, 248));
    drawResRow(resPanelY + 74.0f, "STAMINA", player->getStamina(), player->getMaxStamina(), m_battleVis.displayedPlayerStamina, sf::Color(245, 158, 11));

    // Luminous soft elemental particles
    for (const auto& bp : m_battleParticles) {
        const float t = 1.0f - (bp.life / bp.maxLife);
        const std::uint8_t alpha = static_cast<std::uint8_t>(std::clamp(t * 245.0f, 0.0f, 255.0f));
        if (m_glowTexture.getSize().x > 0) {
            drawGlowCircle(target, bp.pos, bp.radius * 3.1f,
                           sf::Color(bp.color.r, bp.color.g, bp.color.b, alpha));
        } else {
            sf::CircleShape c(bp.radius, 12);
            c.setOrigin({bp.radius, bp.radius});
            c.setPosition(bp.pos);
            c.setFillColor(sf::Color(bp.color.r, bp.color.g, bp.color.b, alpha));
            target.draw(c, sf::BlendAdd);
        }
    }

    for (const auto& bolt : m_lightningBolts) {
        if (bolt.points.size() < 2) continue;
        const float t = 1.0f - (bolt.life / bolt.maxLife);
        const std::uint8_t alpha = static_cast<std::uint8_t>(std::clamp(t * 255.0f, 0.0f, 255.0f));
        sf::VertexArray strip(sf::PrimitiveType::LineStrip, bolt.points.size());
        for (std::size_t i = 0; i < bolt.points.size(); ++i) {
            strip[i] = {bolt.points[i], sf::Color(bolt.color.r, bolt.color.g, bolt.color.b, alpha)};
        }
        target.draw(strip);
    }

    // Expanding shockwaves & slash arcs
    for (const auto& sw : m_shockwaves) {
        const float p = sw.life / sw.maxLife;
        const float fade = 1.0f - p;
        const std::uint8_t alpha = static_cast<std::uint8_t>(std::clamp(fade * 210.0f, 0.0f, 255.0f));
        const float radius = 24.0f + sw.maxRadius * std::sin(p * 1.570796f);

        sf::CircleShape ring(radius, 40);
        ring.setOrigin({radius, radius});
        ring.setPosition(sw.center);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineColor(sf::Color(sw.color.r, sw.color.g, sw.color.b, alpha));
        ring.setOutlineThickness(3.5f * fade + 1.0f);
        target.draw(ring);

        if (sw.showSlash) {
            sf::RectangleShape slash({sw.maxRadius * 1.65f, 4.5f * fade + 1.5f});
            slash.setOrigin({sw.maxRadius * 0.825f, 2.5f});
            slash.setPosition(sw.center);
            slash.setRotation(sf::degrees(sw.slashAngle));
            slash.setFillColor(sf::Color(255, 245, 230, alpha));
            target.draw(slash);
        }
    }

    // Floating damage / healing numbers
    for (const auto& fn : m_floatingNumbers) {
        const float t = fn.life / fn.maxLife;
        const float alphaF = (t < 0.2f) ? (t / 0.2f) : (1.0f - (t - 0.2f) / 0.8f);
        const std::uint8_t alpha = static_cast<std::uint8_t>(std::clamp(alphaF * 255.0f, 0.0f, 255.0f));
        sf::Color col = fn.color;
        col.a = alpha;
        drawCenteredText(target, m_uiBoldFont, fn.text, fn.fontSize, fn.pos, col, true);
    }

    // Battle message banner & Elemental Advantage indicator
    if (!m_battleVis.bannerMessage.empty() && m_battleVis.bannerTimer > 0.0f) {
        const float alphaScale = std::min(1.0f, m_battleVis.bannerTimer * 2.0f);
        const std::uint8_t bgA = static_cast<std::uint8_t>(205.0f * alphaScale);
        const std::uint8_t txtA = static_cast<std::uint8_t>(255.0f * alphaScale);

        sf::RectangleShape msgBox({520.0f, 38.0f});
        msgBox.setPosition({(LOGICAL_WIDTH - 520.0f) * 0.5f, 108.0f});
        msgBox.setFillColor(sf::Color(12, 16, 36, bgA));
        msgBox.setOutlineColor(sf::Color(139, 92, 246, bgA));
        msgBox.setOutlineThickness(1.4f);
        target.draw(msgBox);

        drawCenteredText(target, m_uiBoldFont, m_battleVis.bannerMessage, 16,
                         {LOGICAL_WIDTH * 0.5f, 127.0f}, sf::Color(244, 246, 255, txtA), true);
    }

    if (m_battleVis.advantageTimer > 0.0f) {
        const float alphaScale = std::min(1.0f, m_battleVis.advantageTimer * 2.0f);
        drawCenteredText(target, m_uiBoldFont, "ELEMENTAL ADVANTAGE!", 15,
                         {LOGICAL_WIDTH * 0.5f, 164.0f},
                         sf::Color(251, 191, 36, static_cast<std::uint8_t>(255.0f * alphaScale)), true);
    }

    target.setView(originalView);

    // Bottom Action Dock & 5 Large Action Buttons
    sf::RectangleShape dock({LOGICAL_WIDTH, 118.0f});
    dock.setPosition({0.0f, 602.0f});
    dock.setFillColor(sf::Color(8, 11, 24, 235));
    target.draw(dock);

    sf::RectangleShape dockLine({LOGICAL_WIDTH, 1.5f});
    dockLine.setPosition({0.0f, 602.0f});
    dockLine.setFillColor(sf::Color(54, 68, 114, 190));
    target.draw(dockLine);

    for (const auto& btn : m_battleButtons) {
        drawStyledButton(target, btn, 17.0f);
    }

    // Subtle key hint indicators cleanly placed at top-left of each button
    for (std::size_t i = 0; i < m_battleButtons.size(); ++i) {
        const auto& b = m_battleButtons[i].bounds;
        drawLeftText(target, m_uiFont, "[" + std::to_string(i + 1) + "]", 11,
                     {b.position.x + 10.0f, b.position.y + 8.0f},
                     sf::Color(135, 148, 178, 180), false);
    }
}

void UIManager::renderStoryCamp(sf::RenderTarget& target,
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
                                const std::string& feedbackMsg) {
    drawBackground(target, "menu_bg", 195.0f, 1.03f);
    drawAmbientParticles(target);

    drawCenteredText(target, m_uiBoldFont, "SANCTUARY CAMP", 13,
                     {LOGICAL_WIDTH * 0.5f, 44.0f}, sf::Color(168, 85, 247), true);
    drawCenteredText(target, m_displayFont, "BATTLE VICTORY", 42,
                     {LOGICAL_WIDTH * 0.5f, 84.0f}, sf::Color(246, 248, 255), true);

    const std::string rewardLine = "+" + std::to_string(lastXpGained) + " XP    •    +"
        + std::to_string(lastCoinsGained) + " COINS";
    drawCenteredText(target, m_uiBoldFont, rewardLine, 16,
                     {LOGICAL_WIDTH * 0.5f, 128.0f}, sf::Color(251, 191, 36), true);

    if (leveledUp) {
        drawCenteredText(target, m_uiBoldFont,
                         "LEVEL UP! " + hero.getName() + " reached Level " + std::to_string(hero.getLevel()) + "!",
                         17, {LOGICAL_WIDTH * 0.5f, 158.0f}, sf::Color(74, 222, 128), true);
    }

    // Hero summary card
    const float panelW = 790.0f;
    const float panelH = 186.0f;
    const float panelX = (LOGICAL_WIDTH - panelW) * 0.5f;
    const float panelY = 186.0f;

    sf::RectangleShape card({panelW, panelH});
    card.setPosition({panelX, panelY});
    card.setFillColor(sf::Color(13, 18, 38, 236));
    card.setOutlineColor(sf::Color(72, 62, 134, 220));
    card.setOutlineThickness(1.8f);
    target.draw(card);

    if (const sf::Texture* tex = getTexture(hero.getSpriteKey())) {
        sf::Sprite spr(*tex);
        const sf::Vector2u sz = tex->getSize();
        const float s = std::min(155.0f / sz.x, 155.0f / sz.y);
        spr.setOrigin({sz.x * 0.5f, sz.y * 0.5f});
        spr.setPosition({panelX + 100.0f, panelY + panelH * 0.5f});
        spr.setScale({s, s});
        target.draw(spr);
    }

    drawLeftText(target, m_displayFont, hero.getName() + "  •  Lv." + std::to_string(hero.getLevel()),
                 24, {panelX + 205.0f, panelY + 22.0f}, sf::Color(246, 248, 255), true);

    drawLeftText(target, m_uiBoldFont,
                 "COINS: " + std::to_string(inv.getCoins()) + "    |    POTIONS: " + std::to_string(inv.getPotionCount()),
                 15, {panelX + 205.0f, panelY + 58.0f}, sf::Color(251, 191, 36), false);

    drawLeftText(target, m_uiFont,
                 "HP " + std::to_string(hero.getMaxHp())
                 + "   •   ATK " + std::to_string(hero.getAttack())
                 + "   •   DEF " + std::to_string(hero.getDefense())
                 + "   •   CRIT " + std::to_string(static_cast<int>(hero.getCritChance() * 100.0f)) + "%",
                 15, {panelX + 205.0f, panelY + 90.0f}, sf::Color(203, 213, 225), false);

    // XP Bar
    drawLeftText(target, m_uiBoldFont, "XP", 13, {panelX + 205.0f, panelY + 128.0f}, sf::Color(168, 85, 247), false);
    drawProgressBar(target, {panelX + 240.0f, panelY + 130.0f}, {360.0f, 14.0f},
                    static_cast<float>(xp) / static_cast<float>(std::max(1, xpNext)),
                    sf::Color(168, 85, 247));
    drawLeftText(target, m_uiFont, std::to_string(xp) + " / " + std::to_string(xpNext),
                 13, {panelX + 615.0f, panelY + 127.0f}, sf::Color(203, 213, 225), false);

    // Camp upgrade buttons
    for (std::size_t i = 0; i < m_campUpgradeButtons.size(); ++i) {
        UIButton btn = m_campUpgradeButtons[i];
        const int cost = (i == 2) ? 30 : 40;
        btn.enabled = (inv.getCoins() >= cost);
        drawStyledButton(target, btn, 16.0f);
    }

    if (!feedbackMsg.empty()) {
        drawCenteredText(target, m_uiBoldFont, feedbackMsg, 14,
                         {LOGICAL_WIDTH * 0.5f, 524.0f}, sf::Color(125, 211, 252), true);
    }

    UIButton nextBtn = m_campNextButton;
    const bool isFinalBoss = (nextStageIndex + 1 == totalStages);
    nextBtn.label = isFinalBoss ? "FACE FINAL BOSS" : ("STAGE " + std::to_string(nextStageIndex + 1) + " / " + std::to_string(totalStages));
    nextBtn.subLabel = "Next: " + nextEnemyName + " (" + elementToString(nextEnemyElement) + ")";
    nextBtn.accentColor = isFinalBoss ? sf::Color(168, 85, 247) : getElementColor(nextEnemyElement);
    drawStyledButton(target, nextBtn, 18.0f);
}

void UIManager::renderWaveCleared(sf::RenderTarget& target,
                                  const Character& hero,
                                  const Inventory& inv,
                                  int clearedWave,
                                  int bestWave,
                                  bool leveledUp,
                                  bool bonusPotion,
                                  int healedBetweenWaves) {
    drawBackground(target, "arena_bg", 195.0f, 1.02f);
    drawAmbientParticles(target);

    drawCenteredText(target, m_uiBoldFont, "SURVIVAL MODE", 13,
                     {LOGICAL_WIDTH * 0.5f, 70.0f}, sf::Color(56, 189, 248), true);
    drawCenteredText(target, m_displayFont, "WAVE " + std::to_string(clearedWave) + " CLEARED!", 48,
                     {LOGICAL_WIDTH * 0.5f, 122.0f}, sf::Color(246, 248, 255), true);

    sf::RectangleShape card({640.0f, 270.0f});
    card.setPosition({(LOGICAL_WIDTH - 640.0f) * 0.5f, 200.0f});
    card.setFillColor(sf::Color(13, 18, 38, 236));
    card.setOutlineColor(sf::Color(56, 189, 248, 210));
    card.setOutlineThickness(1.8f);
    target.draw(card);

    if (const sf::Texture* tex = getTexture(hero.getSpriteKey())) {
        sf::Sprite spr(*tex);
        const sf::Vector2u sz = tex->getSize();
        const float s = std::min(165.0f / sz.x, 190.0f / sz.y);
        spr.setOrigin({sz.x * 0.5f, sz.y * 0.5f});
        spr.setPosition({440.0f, 335.0f});
        spr.setScale({s, s});
        target.draw(spr);
    }

    drawLeftText(target, m_displayFont, hero.getName() + "  Lv." + std::to_string(hero.getLevel()),
                 24, {560.0f, 232.0f}, sf::Color(246, 248, 255), true);
    drawLeftText(target, m_uiFont,
                 "HP: " + std::to_string(hero.getHp()) + " / " + std::to_string(hero.getMaxHp())
                 + "   (+" + std::to_string(healedBetweenWaves) + " recovered)",
                 15, {560.0f, 275.0f}, sf::Color(74, 222, 128), false);
    drawLeftText(target, m_uiFont,
                 "Potions: " + std::to_string(inv.getPotionCount())
                 + "   •   Best Wave: " + std::to_string(bestWave),
                 15, {560.0f, 308.0f}, sf::Color(203, 213, 225), false);

    if (leveledUp) {
        drawLeftText(target, m_uiBoldFont, "LEVEL UP! Stats increased!", 16,
                     {560.0f, 348.0f}, sf::Color(251, 191, 36), false);
    }
    if (bonusPotion) {
        drawLeftText(target, m_uiBoldFont, "BONUS: +1 Crimson Potion earned!", 16,
                     {560.0f, 382.0f}, sf::Color(244, 114, 182), false);
    }

    UIButton nextBtn = m_campNextButton;
    nextBtn.label = "START WAVE " + std::to_string(clearedWave + 1);
    nextBtn.subLabel = ((clearedWave + 1) % 5 == 0) ? "Warning: Boss Wave Incoming!" : "Enemies grow stronger";
    nextBtn.accentColor = ((clearedWave + 1) % 5 == 0) ? sf::Color(168, 85, 247) : sf::Color(56, 189, 248);
    drawStyledButton(target, nextBtn, 19.0f);
}

void UIManager::renderEndScreen(sf::RenderTarget& target,
                                bool isVictory,
                                GameMode mode,
                                const Character& hero,
                                int stageOrWaveReached,
                                int bestSurvivalWave,
                                bool isNewRecord) {
    drawBackground(target, isVictory ? "menu_bg" : "arena_bg", isVictory ? 150.0f : 205.0f, 1.03f);
    drawAmbientParticles(target);

    const sf::Color titleGlow = isVictory ? sf::Color(249, 115, 22, 120) : sf::Color(225, 29, 72, 95);
    drawGlowCircle(target, {LOGICAL_WIDTH * 0.5f, 270.0f}, 240.0f, titleGlow);

    const std::string title = isVictory ? "VICTORY!" : "DEFEATED";
    const sf::Color titleCol = isVictory ? sf::Color(251, 191, 36) : sf::Color(248, 113, 113);
    drawCenteredText(target, m_displayFont, title, 58, {LOGICAL_WIDTH * 0.5f, 118.0f}, titleCol, true);

    const std::string subtitle = isVictory
        ? "Malakor has fallen. You are an Elemental Legend!"
        : (mode == GameMode::Story
            ? ("Fallen on Stage " + std::to_string(stageOrWaveReached + 1))
            : ("Survived " + std::to_string(std::max(0, stageOrWaveReached - 1)) + " Waves"));
    drawCenteredText(target, m_displayFont, subtitle, 21, {LOGICAL_WIDTH * 0.5f, 174.0f},
                     sf::Color(226, 232, 240), true);

    if (const sf::Texture* tex = getTexture(hero.getSpriteKey())) {
        sf::Sprite spr(*tex);
        const sf::Vector2u sz = tex->getSize();
        const float s = std::min(220.0f / sz.x, 230.0f / sz.y);
        spr.setOrigin({sz.x * 0.5f, sz.y * 0.5f});
        spr.setPosition({LOGICAL_WIDTH * 0.5f, 330.0f});
        spr.setScale({s, s});
        if (!isVictory) {
            spr.setColor(sf::Color(150, 155, 180, 210));
        }
        target.draw(spr);
    }

    if (mode == GameMode::Survival) {
        const std::string recLine = isNewRecord
            ? ("NEW RECORD! Highest Wave Survived: " + std::to_string(bestSurvivalWave))
            : ("Highest Wave Survived: " + std::to_string(bestSurvivalWave));
        drawCenteredText(target, m_uiBoldFont, recLine, 17,
                         {LOGICAL_WIDTH * 0.5f, 476.0f},
                         isNewRecord ? sf::Color(251, 191, 36) : sf::Color(148, 163, 184), true);
    } else {
        drawCenteredText(target, m_uiBoldFont,
                         hero.getName() + "  •  Final Level " + std::to_string(hero.getLevel()),
                         17, {LOGICAL_WIDTH * 0.5f, 476.0f}, sf::Color(196, 181, 253), true);
    }

    for (const auto& btn : m_endScreenButtons) {
        drawStyledButton(target, btn, 18.0f);
    }

    // Smooth black fade-in transition overlay
    if (m_overlayFade < 1.0f) {
        sf::RectangleShape fade({LOGICAL_WIDTH, LOGICAL_HEIGHT});
        fade.setFillColor(sf::Color(5, 7, 15, static_cast<std::uint8_t>((1.0f - m_overlayFade) * 230.0f)));
        target.draw(fade);
    }
}

} // namespace el
