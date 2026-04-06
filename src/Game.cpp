#include "Game.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>

namespace {
    constexpr float PI = 3.1415926535f;

    float clampf(float value, float minValue, float maxValue) {
        return std::max(minValue, std::min(value, maxValue));
    }

    bool pointInRect(const sf::Vector2f& point, const sf::FloatRect& rect) {
        return rect.contains(point.x, point.y);
    }

    sf::FloatRect playingMenuButtonRect(const sf::Vector2u& windowSize) {
        return { 18.f, static_cast<float>(windowSize.y) - 52.f, 120.f, 42.f };
    }

    std::string levelTextureFolder(const std::string& file) {
        return "assets/images/backgrounds/" + file;
    }

    std::string plantTexturePath(const std::string& file) {
        return "assets/images/plants/" + file;
    }

    std::string zombieTexturePath(const std::string& file) {
        return "assets/images/zombies/" + file;
    }

    std::string uiTexturePath(const std::string& file) {
        return "assets/images/ui/" + file;
    }

    std::string projectileTexturePath(const std::string& file) {
        return "assets/images/projectiles/" + file;
    }

    std::string effectTexturePath(const std::string& file) {
        return "assets/images/effects/" + file;
    }

    std::string peaPodTextureName(int heads) {
        const int clampedHeads = std::max(1, std::min(heads, 5));
        return "pea_pod_" + std::to_string(clampedHeads) + ".png";
    }

    std::string sfxPath(const std::string& file) {
        return "assets/audio/sfx/" + file;
    }

    std::vector<ZombieType> randomZombiePoolForLevel(int levelIndex) {
        switch (levelIndex) {
        case 0:
            return {
                ZombieType::Basic, ZombieType::Basic, ZombieType::Basic, ZombieType::Basic,
                ZombieType::Cone, ZombieType::Cone
            };
        case 1:
            return {
                ZombieType::Basic, ZombieType::Basic, ZombieType::Cone, ZombieType::Cone,
                ZombieType::Imp, ZombieType::Imp, ZombieType::Bucket
            };
        case 2:
            return {
                ZombieType::Basic, ZombieType::Basic, ZombieType::Cone, ZombieType::Cone,
                ZombieType::Bucket, ZombieType::Football, ZombieType::Imp
            };
        case 3:
            return {
                ZombieType::Basic, ZombieType::Cone, ZombieType::Bucket, ZombieType::Football,
                ZombieType::Imp, ZombieType::Imp, ZombieType::Cone, ZombieType::Bucket
            };
        default:
            return {
                ZombieType::Basic, ZombieType::Cone, ZombieType::Bucket, ZombieType::Football,
                ZombieType::Ra, ZombieType::Imp, ZombieType::Cone, ZombieType::Bucket,
                ZombieType::Football, ZombieType::Ra
            };
        }
    }


    constexpr std::array<float, 5> kGameSpeedValues{ 1.f, 1.25f, 1.5f, 2.f, 4.f };
    constexpr std::array<const char*, 5> kGameSpeedLabels{ "1x", "1.25x", "1.5x", "2x", "4x" };

    int gGameSpeedIndex = 0;

    float gameSpeedValue() {
        return kGameSpeedValues[gGameSpeedIndex];
    }

    const char* gameSpeedLabel() {
        return kGameSpeedLabels[gGameSpeedIndex];
    }

    void changeGameSpeed(int delta) {
        gGameSpeedIndex = std::clamp(
            gGameSpeedIndex + delta,
            0,
            static_cast<int>(kGameSpeedValues.size()) - 1
        );
    }

    float speedControlsBaseX(const std::vector<sf::FloatRect>& plantCardRects, const sf::FloatRect& topPanelRect) {
        if (plantCardRects.empty()) {
            return topPanelRect.left + 230.f;
        }
        return plantCardRects.back().left + plantCardRects.back().width + 24.f;
    }

    sf::FloatRect speedMinusButtonRect(const std::vector<sf::FloatRect>& plantCardRects, const sf::FloatRect& topPanelRect) {
        const float x = speedControlsBaseX(plantCardRects, topPanelRect);
        return { x, topPanelRect.top + 18.f, 36.f, 36.f };
    }

    sf::FloatRect speedValueRect(const std::vector<sf::FloatRect>& plantCardRects, const sf::FloatRect& topPanelRect) {
        const float x = speedControlsBaseX(plantCardRects, topPanelRect) + 44.f;
        return { x, topPanelRect.top + 18.f, 76.f, 36.f };
    }

    sf::FloatRect speedPlusButtonRect(const std::vector<sf::FloatRect>& plantCardRects, const sf::FloatRect& topPanelRect) {
        const float x = speedControlsBaseX(plantCardRects, topPanelRect) + 128.f;
        return { x, topPanelRect.top + 18.f, 36.f, 36.f };
    }

    constexpr float VolumeHoldStartDelay = 0.30f;
    constexpr float VolumeHoldRepeatInterval = 0.05f;
    constexpr float VolumeClickStep = 5.f;
    constexpr float VolumeHoldStep = 2.f;

    bool gVolumeMinusHeld = false;
    bool gVolumePlusHeld = false;
    bool gVolumeSliderDragging = false;
    float gVolumeHoldDelayTimer = 0.f;
    float gVolumeHoldRepeatTimer = 0.f;

    sf::FloatRect makeVolumeSliderTrack(const sf::FloatRect& minusButton, const sf::FloatRect& plusButton) {
        const float left = minusButton.left + minusButton.width + 18.f;
        const float right = plusButton.left - 18.f;
        const float width = std::max(40.f, right - left);
        return { left, minusButton.top + minusButton.height * 0.5f - 4.f, width, 8.f };
    }

    float volumeFromMouseX(float x, const sf::FloatRect& track) {
        return clampf(((x - track.left) / track.width) * 100.f, 0.f, 100.f);
    }

    float knobCenterX(float volume, const sf::FloatRect& track) {
        return track.left + track.width * (clampf(volume, 0.f, 100.f) / 100.f);
    }

    float gMusicVolume = 70.f;
    bool gMusicSliderDragging = false;

    sf::FloatRect makeMusicSliderTrack(const sf::FloatRect& minusButton, const sf::FloatRect& plusButton) {
        const auto volumeTrack = makeVolumeSliderTrack(minusButton, plusButton);
        return { volumeTrack.left, volumeTrack.top + 72.f, volumeTrack.width, volumeTrack.height };
    }

    sf::FloatRect makeMusicKnobRect(float musicVolume, const sf::FloatRect& track) {
        return {
            knobCenterX(musicVolume, track) - 12.f,
            track.top - 10.f,
            24.f,
            28.f
        };
    }

    sf::FloatRect levelGridRectForWindow(int levelIndex, float width, float height) {
        switch (levelIndex) {
        case 0: // День
            return { width * 0.147f, height * 0.206f, width * 0.683f, height * 0.653f };
        case 1: // Ночь
            return { width * 0.147f, height * 0.206f, width * 0.683f, height * 0.653f };
        case 2: // Дикий запад
            return { width * 0.122f, height * 0.206f, width * 0.736f, height * 0.653f };
        case 3: // Затерянный город
            return { width * 0.125f, height * 0.210f, width * 0.720f, height * 0.648f };
        case 4: // Египет
            return { width * 0.143f, height * 0.205f, width * 0.705f, height * 0.650f };
        default:
            return { 170.f, 170.f, width - 290.f, height - 240.f };
        }
    }

    void resetVolumeInputState() {
        gVolumeMinusHeld = false;
        gVolumePlusHeld = false;
        gVolumeSliderDragging = false;
        gMusicSliderDragging = false;
        gVolumeHoldDelayTimer = 0.f;
        gVolumeHoldRepeatTimer = 0.f;
    }
}

Game::Game()
    : resolutions_{ {{1280, 720}, {1600, 900}, {1920, 1080}} }, rng_(std::random_device{}()) {
    recreateWindow();
    //soundPool_.reserve(32);
    loadFont();
    loadAudio();
    buildDefinitions();
    buildLevels();
}

void Game::run() {
    while (window_.isOpen()) {
        processEvents();
        const float dt = std::min(clock_.restart().asSeconds(), 0.05f);
        update(dt);
        render();
    }
}

void Game::updateLayout(float width, float height) {
    const sf::FloatRect oldGridRect = gridRect_;
    const bool hadGridRect = oldGridRect.width > 1.f && oldGridRect.height > 1.f;

    topPanelRect_ = { 40.f, 24.f, width - 80.f, 120.f };
    gridRect_ = levelGridRectForWindow(currentLevel_, width, height);
    settingsButton_ = { width - 220.f, height - 86.f, 180.f, 50.f };
    backButton_ = { width - 430.f, height - 86.f, 160.f, 50.f };
    applyButton_ = { width - 250.f, height - 86.f, 200.f, 50.f };
    minusVolumeButton_ = { 300.f, 220.f, 44.f, 44.f };
    plusVolumeButton_ = { 520.f, 220.f, 44.f, 44.f };
    prevResolutionButton_ = { 300.f, 390.f, 44.f, 44.f };
    nextResolutionButton_ = { 520.f, 390.f, 44.f, 44.f };
    fullscreenToggleButton_ = { 300.f, 490.f, 264.f, 50.f };

    pausePanelRect_ = { width * 0.5f - 220.f, height * 0.5f - 185.f, 440.f, 330.f };
    pauseResumeButton_ = { pausePanelRect_.left + 80.f, pausePanelRect_.top + 82.f, 280.f, 46.f };
    pauseMenuButton_ = { pausePanelRect_.left + 80.f, pausePanelRect_.top + 138.f, 280.f, 46.f };
    pauseSettingsButton_ = { pausePanelRect_.left + 80.f, pausePanelRect_.top + 194.f, 280.f, 46.f };
    pauseExitButton_ = { pausePanelRect_.left + 80.f, pausePanelRect_.top + 250.f, 280.f, 46.f };

    levelButtons_.clear();
    const float bw = 260.f;
    const float bh = 120.f;
    const float gapX = 50.f;
    const float gapY = 35.f;
    const float startX = (width - (2.f * bw + gapX)) * 0.5f;
    const float startY = 150.f;
    for (int i = 0; i < 5; ++i) {
        const int col = i % 2;
        const int row = i / 2;
        const float x = startX + col * (bw + gapX);
        const float y = startY + row * (bh + gapY);
        levelButtons_.push_back({ x, y, bw, bh });
    }

    plantCardRects_.clear();
    if (currentLevel_ >= 0 && currentLevel_ < static_cast<int>(levels_.size())) {
        const auto& level = levels_[currentLevel_];
        const float cardW = 92.f;
        const float cardH = 92.f;
        const float cardsStartX = topPanelRect_.left + 230.f;
        const float cardsY = topPanelRect_.top + 14.f;
        for (size_t i = 0; i < level.availablePlants.size(); ++i) {
            plantCardRects_.push_back({ cardsStartX + i * (cardW + 10.f), cardsY, cardW, cardH });
        }
    }

    if (hadGridRect && currentLevel_ >= 0) {
        const float scaleX = gridRect_.width / oldGridRect.width;
        const float scaleY = gridRect_.height / oldGridRect.height;
        const auto remapX = [&](float x) {
            return gridRect_.left + (x - oldGridRect.left) * scaleX;
            };
        const auto remapY = [&](float y) {
            return gridRect_.top + (y - oldGridRect.top) * scaleY;
            };

        for (auto& zombie : zombies_) {
            zombie.x = remapX(zombie.x);
        }

        for (auto& projectile : projectiles_) {
            projectile.x = remapX(projectile.x);
            projectile.y = remapY(projectile.y);
            projectile.baseY = remapY(projectile.baseY);
            projectile.vx *= scaleX;
            projectile.traveled *= scaleX;
            projectile.maxArcDistance *= scaleX;
        }

        for (auto& mower : mowers_) {
            mower.x = remapX(mower.x);
        }
    }
    else {
        for (int row = 0; row < Rows; ++row) {
            mowers_[row].x = gridRect_.left - 55.f;
        }
    }
}

void Game::recreateWindow() {
    const auto size = fullscreen_ ? sf::VideoMode::getDesktopMode()
        : sf::VideoMode(resolutions_[resolutionIndex_].x, resolutions_[resolutionIndex_].y);
    const auto style = fullscreen_ ? sf::Style::Fullscreen
        : (sf::Style::Titlebar | sf::Style::Close | sf::Style::Resize);
    window_.create(size, "PVZ Coursework SFML", style);
    window_.setFramerateLimit(60);

    updateLayout(static_cast<float>(size.width), static_cast<float>(size.height));
}

void Game::toggleFullscreen() {
    fullscreen_ = !fullscreen_;
    recreateWindow();
}

void Game::loadFont() {
    const std::vector<std::string> candidates = {
        "assets/fonts/main.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf"
    };
    for (const auto& path : candidates) {
        if (std::filesystem::exists(path) && font_.loadFromFile(path)) {
            fontLoaded_ = true;
            return;
        }
    }
}

void Game::loadAudio() {
    music_.setVolume(gMusicVolume);
    if (std::filesystem::exists("assets/audio/music/menu_theme.ogg")) {
        if (music_.openFromFile("assets/audio/music/menu_theme.ogg")) {
            music_.setLoop(true);
            music_.play();
        }
    }

    const std::vector<std::pair<std::string, std::string>> sfx = {
        {"click", sfxPath("click.wav")},
        {"shoot", sfxPath("shoot.wav")},
        {"plant", sfxPath("plant.wav")},
        {"boom", sfxPath("boom.wav")},
        {"sun", sfxPath("sun.wav")},
        {"hit", sfxPath("hit.wav")},
        {"mower", sfxPath("mower.wav")},
        {"win", sfxPath("win.wav")},
        {"lose", sfxPath("lose.wav")}
    };

    //for (const auto& [name, path] : sfx) {
    //    if (!std::filesystem::exists(path)) {
    //        continue;
    //    }
    //    sf::SoundBuffer buffer;
    //    if (buffer.loadFromFile(path)) {
    //        soundBuffers_[name] = buffer;
    //    }
    //}

    for (const auto& [name, path] : sfx) {
        if (!std::filesystem::exists(path)) {
            continue;
        }

        sf::SoundBuffer buffer;
        if (buffer.loadFromFile(path)) {
            soundBuffers_[name] = buffer;
        }
    }
}

void Game::addSuns(int amount) {
    suns_ = std::clamp(suns_ + amount, 0, MaxSuns);
}

void Game::buildDefinitions() {
    plantDefinitions_[PlantType::Peashooter] = { "Горохострел", 100, 140.f, 20.f, 1.2f, 2000.f, false, 6.f, 25, false, 0.6f, 150.f, false, false, false, false, 0.f, 1, 8.f, sf::Color(77, 200, 77), "peashooter.png" };
    plantDefinitions_[PlantType::WallNut] = { "Стена-орех", 50, 700.f, 0.f, 1000.f, 0.f, false, 6.f, 25, false, 0.6f, 150.f, true, false, false, false, 0.f, 1, 8.f, sf::Color(180, 120, 60), "wallnut.png" };
    plantDefinitions_[PlantType::Sunflower] = { "Подсолнух", 50, 160.f, 0.f, 1000.f, 0.f, true, 6.f, 25, false, 0.6f, 150.f, false, false, false, false, 0.f, 1, 8.f, sf::Color(255, 220, 70), "sunflower.png" };
    plantDefinitions_[PlantType::Repeater] = { "Повторитель", 200, 160.f, 20.f, 1.1f, 2000.f, false, 6.f, 25, false, 0.6f, 150.f, false, false, false, false, 0.f, 1, 8.f, sf::Color(80, 180, 80), "repeater.png" };
    plantDefinitions_[PlantType::CherryBomb] = { "Вишневая бомба", 150, 9999.f, 1800.f, 1000.f, 0.f, false, 6.f, 25, true, 0.6f, 180.f, false, false, false, false, 0.f, 1, 8.f, sf::Color(220, 50, 70), "cherry_bomb.png" };
    plantDefinitions_[PlantType::TallNut] = { "Высокий орех", 125, 1400.f, 0.f, 1000.f, 0.f, false, 6.f, 25, false, 0.6f, 150.f, true, false, false, false, 0.f, 1, 8.f, sf::Color(140, 95, 45), "tallnut.png" };
    plantDefinitions_[PlantType::PeaPod] = { "Гороховый стручок", 175, 200.f, 14.f, 1.1f, 2000.f, false, 6.f, 25, false, 0.6f, 150.f, false, false, false, false, 0.f, 5, 8.f, sf::Color(55, 170, 65), "pea_pod_1.png" };
    plantDefinitions_[PlantType::CabbagePult] = { "Кочан капусты", 100, 150.f, 40.f, 2.4f, 2000.f, false, 6.f, 25, false, 0.6f, 150.f, false, true, false, false, 0.f, 1, 8.f, sf::Color(90, 150, 90), "cabbage_pult.png" };
    plantDefinitions_[PlantType::Endurian] = { "Эндуриан", 125, 900.f, 0.f, 1000.f, 0.f, false, 6.f, 25, false, 0.6f, 150.f, true, false, false, true, 30.f, 1, 8.f, sf::Color(70, 130, 70), "endurian.png" };
    plantDefinitions_[PlantType::SunShroom] = { "Солнечный гриб", 25, 110.f, 0.f, 1000.f, 0.f, true, 5.f, 20, false, 0.6f, 150.f, false, false, false, false, 0.f, 1, 8.f, sf::Color(190, 120, 230), "sun_shroom.png" };
    plantDefinitions_[PlantType::PuffShroom] = { "Гриб-стрелок", 25, 90.f, 12.f, 1.0f, 220.f, false, 6.f, 25, false, 0.6f, 150.f, false, false, true, false, 0.f, 1, 8.f, sf::Color(140, 110, 220), "puff_shroom.png" };

    zombieDefinitions_[ZombieType::Basic] = { "Обычный", 120.f, 34.f, 18.f, 1.0f, false, 7.f, 15, sf::Color(120, 160, 120), "basic_zombie.png" };
    zombieDefinitions_[ZombieType::Football] = { "Футболист", 280.f, 55.f, 26.f, 0.8f, false, 7.f, 15, sf::Color(180, 60, 60), "football_zombie.png" };
    zombieDefinitions_[ZombieType::Flag] = { "С флагом", 150.f, 40.f, 18.f, 1.0f, false, 7.f, 15, sf::Color(180, 180, 100), "flag_zombie.png" };
    zombieDefinitions_[ZombieType::Cone] = { "Конус", 220.f, 33.f, 20.f, 1.0f, false, 7.f, 15, sf::Color(255, 120, 40), "cone_zombie.png" };
    zombieDefinitions_[ZombieType::Bucket] = { "Ведро", 320.f, 30.f, 22.f, 1.0f, false, 7.f, 15, sf::Color(120, 120, 160), "bucket_zombie.png" };
    zombieDefinitions_[ZombieType::Gargantuar] = { "Гаргантюа", 1200.f, 19.f, 45.f, 0.9f, false, 7.f, 15, sf::Color(90, 70, 70), "gargantuar.png" };
    zombieDefinitions_[ZombieType::Ra] = { "Ра", 260.f, 31.f, 20.f, 1.0f, true, 6.f, 15, sf::Color(220, 180, 70), "ra_zombie.png" };
    zombieDefinitions_[ZombieType::Imp] = { "Бес", 80.f, 65.f, 12.f, 0.9f, false, 7.f, 15, sf::Color(180, 130, 90), "imp_zombie.png" };
}

void Game::buildLevels() {
    levels_.clear();

    levels_.push_back({
        "Уровень 1",
        "Лужайка днем",
        "level_day.png",
        "mower_day.png",
        {PlantType::Peashooter, PlantType::WallNut, PlantType::Sunflower, PlantType::Repeater, PlantType::CherryBomb},
        {
            {2.0f, ZombieType::Basic, 0, 1}, {3.5f, ZombieType::Basic, 2, 1}, {5.0f, ZombieType::Basic, 4, 1}, {6.5f, ZombieType::Cone, 1, 1}, {8.0f, ZombieType::Basic, 3, 1},
            {14.0f, ZombieType::Basic, 3, 2}, {15.5f, ZombieType::Basic, 0, 2}, {17.0f, ZombieType::Cone, 2, 2}, {18.5f, ZombieType::Basic, 4, 2}, {20.0f, ZombieType::Basic, 1, 2}, {21.5f, ZombieType::Cone, 3, 2},
            {28.0f, ZombieType::Flag, 1, 3}, {29.5f, ZombieType::Football, 4, 3}, {31.0f, ZombieType::Cone, 2, 3}, {32.5f, ZombieType::Basic, 0, 3}, {34.0f, ZombieType::Basic, 3, 3},
            {40.0f, ZombieType::Basic, 4, 4}, {41.5f, ZombieType::Cone, 1, 4}, {43.0f, ZombieType::Basic, 0, 4}, {44.5f, ZombieType::Basic, 4, 4}, {46.0f, ZombieType::Cone, 3, 4}, {47.5f, ZombieType::Basic, 0, 4}
        },
        4
        });

    levels_.push_back({
        "Уровень 2",
        "Лужайка ночью",
        "level_night.png",
        "mower_night.png",
        {PlantType::PuffShroom, PlantType::SunShroom, PlantType::WallNut, PlantType::CherryBomb, PlantType::Repeater},
        {
            {2.0f, ZombieType::Basic, 1, 1}, {3.5f, ZombieType::Imp, 4, 1}, {5.0f, ZombieType::Basic, 0, 1}, {6.5f, ZombieType::Imp, 2, 1}, {8.0f, ZombieType::Cone, 3, 1},
            {10.5f, ZombieType::Cone, 2, 2}, {12.0f, ZombieType::Basic, 3, 2}, {13.5f, ZombieType::Imp, 1, 2}, {15.0f, ZombieType::Cone, 4, 2}, {16.5f, ZombieType::Basic, 0, 2}, {18.0f, ZombieType::Imp, 2, 2},
            {21.5f, ZombieType::Flag, 2, 3}, {23.0f, ZombieType::Football, 0, 3}, {24.5f, ZombieType::Bucket, 3, 3}, {26.0f, ZombieType::Imp, 4, 3}, {27.5f, ZombieType::Cone, 1, 3},
            {31.0f, ZombieType::Cone, 1, 4}, {32.2f, ZombieType::Bucket, 2, 4}, {33.7f, ZombieType::Imp, 0, 4},
            {35.2f, ZombieType::Basic, 4, 5}, {36.7f, ZombieType::Bucket, 3, 5}, {38.2f, ZombieType::Imp, 1, 5}
        },
        5
        });

    levels_.push_back({
        "Уровень 3",
        "Дикий запад",
        "level_wild_west.png",
        "mower_wild_west.png",
        {PlantType::Peashooter, PlantType::Sunflower, PlantType::WallNut, PlantType::TallNut, PlantType::PeaPod, PlantType::CherryBomb},
        {
            {2.0f, ZombieType::Basic, 0, 1}, {3.5f, ZombieType::Basic, 2, 1}, {5.0f, ZombieType::Cone, 4, 1}, {6.5f, ZombieType::Basic, 1, 1}, {8.0f, ZombieType::Cone, 3, 1},
            {10.0f, ZombieType::Football, 1, 2}, {11.5f, ZombieType::Basic, 3, 2}, {13.0f, ZombieType::Bucket, 0, 2}, {14.5f, ZombieType::Imp, 4, 2}, {16.0f, ZombieType::Cone, 2, 2}, {17.5f, ZombieType::Basic, 1, 2},
            {20.5f, ZombieType::Flag, 2, 3}, {22.0f, ZombieType::Football, 4, 3}, {23.5f, ZombieType::Bucket, 3, 3}, {25.0f, ZombieType::Cone, 1, 3}, {26.5f, ZombieType::Basic, 0, 3},
            {29.5f, ZombieType::Bucket, 4, 4}, {31.0f, ZombieType::Basic, 0, 4}, {32.5f, ZombieType::Football, 2, 4}, {34.0f, ZombieType::Imp, 3, 4}, {35.5f, ZombieType::Cone, 1, 4},
            {38.5f, ZombieType::Flag, 1, 5}, {39.8f, ZombieType::Bucket, 0, 5},
            {41.1f, ZombieType::Cone, 4, 6}, {42.6f, ZombieType::Basic, 2, 6}, {44.0f, ZombieType::Football, 3, 6}
        },
        6
        });

    levels_.push_back({
        "Уровень 4",
        "Затерянный город",
        "level_lost_city.png",
        "mower_lost_city.png",
        {PlantType::Peashooter, PlantType::Sunflower, PlantType::Endurian, PlantType::WallNut, PlantType::Repeater, PlantType::CherryBomb},
        {
            {2.0f, ZombieType::Basic, 0, 1}, {3.2f, ZombieType::Cone, 1, 1}, {4.8f, ZombieType::Basic, 4, 1}, {6.0f, ZombieType::Imp, 2, 1}, {7.4f, ZombieType::Basic, 3, 1},
            {10.0f, ZombieType::Bucket, 2, 2}, {11.5f, ZombieType::Football, 3, 2}, {13.0f, ZombieType::Basic, 1, 2}, {14.5f, ZombieType::Imp, 0, 2}, {16.0f, ZombieType::Cone, 4, 2}, {17.3f, ZombieType::Basic, 2, 2},
            {20.5f, ZombieType::Flag, 4, 3}, {21.7f, ZombieType::Bucket, 2, 3}, {23.0f, ZombieType::Football, 0, 3}, {24.3f, ZombieType::Imp, 1, 3}, {25.6f, ZombieType::Cone, 3, 3},
            {29.0f, ZombieType::Cone, 3, 4}, {30.3f, ZombieType::Bucket, 4, 4}, {31.6f, ZombieType::Football, 2, 4}, {33.0f, ZombieType::Basic, 0, 4}, {34.3f, ZombieType::Imp, 1, 4},
            {38.0f, ZombieType::Flag, 1, 5}, {39.2f, ZombieType::Bucket, 3, 5}, {40.5f, ZombieType::Imp, 4, 5}, {41.8f, ZombieType::Cone, 0, 5}, {43.1f, ZombieType::Football, 2, 5},
            {47.0f, ZombieType::Football, 2, 6}, {48.2f, ZombieType::Bucket, 1, 6}, {49.5f, ZombieType::Cone, 4, 6},
            {50.8f, ZombieType::Imp, 3, 7}, {52.1f, ZombieType::Bucket, 0, 7}, {53.4f, ZombieType::Cone, 2, 7}
        },
        7
        });

    levels_.push_back({
        "Уровень 5",
        "Древний Египет",
        "level_egypt.png",
        "mower_egypt.png",
        {PlantType::CabbagePult, PlantType::Sunflower, PlantType::WallNut, PlantType::CherryBomb, PlantType::Repeater},
        {
            {2.0f, ZombieType::Basic, 2, 1}, {3.6f, ZombieType::Ra, 4, 1}, {5.2f, ZombieType::Cone, 1, 1}, {6.8f, ZombieType::Basic, 0, 1}, {8.4f, ZombieType::Imp, 3, 1},
            {19.0f, ZombieType::Bucket, 0, 2}, {20.6f, ZombieType::Ra, 3, 2}, {22.2f, ZombieType::Football, 4, 2}, {23.8f, ZombieType::Basic, 2, 2}, {25.4f, ZombieType::Cone, 1, 2}, {27.0f, ZombieType::Imp, 0, 2},
            {38.5f, ZombieType::Flag, 1, 3}, {40.1f, ZombieType::Bucket, 4, 3}, {41.7f, ZombieType::Ra, 0, 3}, {43.3f, ZombieType::Imp, 3, 3}, {44.9f, ZombieType::Cone, 2, 3}, {46.5f, ZombieType::Basic, 1, 3},
            {58.5f, ZombieType::Football, 4, 4}, {60.1f, ZombieType::Bucket, 2, 4}, {61.7f, ZombieType::Ra, 1, 4}, {63.3f, ZombieType::Cone, 0, 4}, {64.9f, ZombieType::Basic, 3, 4}, {66.5f, ZombieType::Imp, 4, 4},
            {81.0f, ZombieType::Flag, 2, 5}, {82.6f, ZombieType::Gargantuar, 4, 5}, {84.2f, ZombieType::Bucket, 0, 5}, {85.8f, ZombieType::Ra, 3, 5}, {87.4f, ZombieType::Imp, 1, 5}, {89.0f, ZombieType::Cone, 2, 5},
            {104.0f, ZombieType::Bucket, 1, 6}, {105.6f, ZombieType::Football, 2, 6}, {107.2f, ZombieType::Ra, 4, 6}, {108.8f, ZombieType::Cone, 0, 6}, {110.4f, ZombieType::Imp, 3, 6}, {112.0f, ZombieType::Bucket, 2, 6},
            {129.0f, ZombieType::Flag, 4, 7}, {130.6f, ZombieType::Gargantuar, 2, 7}, {132.2f, ZombieType::Bucket, 0, 7}, {133.8f, ZombieType::Ra, 1, 7},
            {135.4f, ZombieType::Cone, 3, 8}, {137.0f, ZombieType::Imp, 4, 8}, {138.6f, ZombieType::Football, 2, 8}
        },
        8
        });
}

void Game::resetLevel(int levelIndex) {
    currentLevel_ = levelIndex;
    updateLayout(static_cast<float>(window_.getSize().x), static_cast<float>(window_.getSize().y));
    levelTimer_ = 0.f;
    nextSpawnIndex_ = 0;
    currentWave_ = 1;
    suns_ = 200;
    passiveSunTimer_ = 0.f;
    selectedPlantType_.reset();
    plants_.clear();
    zombies_.clear();
    projectiles_.clear();

    const float cellHeight = gridRect_.height / static_cast<float>(Rows);
    for (int row = 0; row < Rows; ++row) {
        mowers_[row] = { row, gridRect_.left - 55.f, false, false };
        mowers_[row].x = gridRect_.left - 55.f;
    }

    plantCardRects_.clear();
    auto& level = levels_[currentLevel_];

    level.spawns.clear();

    std::uniform_int_distribution<int> rowDist(0, Rows - 1);
    std::uniform_real_distribution<float> intraWaveGap(0.9f, 1.6f);
    std::uniform_real_distribution<float> interWavePause(4.5f, 6.5f);

    float spawnTime = 2.f;

    for (int wave = 1; wave <= level.totalWaves; ++wave) {
        if (wave > 1) {
            spawnTime += interWavePause(rng_);
        }

        const auto pool = randomZombiePoolForLevel(currentLevel_);
        std::uniform_int_distribution<int> typeDist(0, static_cast<int>(pool.size()) - 1);

        int zombiesInWave = 3 + currentLevel_ + wave;

        if (wave == level.totalWaves) {
            level.spawns.push_back({ spawnTime, ZombieType::Flag, rowDist(rng_), wave });
            spawnTime += intraWaveGap(rng_);
            zombiesInWave += 2;
        }

        for (int i = 0; i < zombiesInWave; ++i) {
            ZombieType type = pool[typeDist(rng_)];

            if (currentLevel_ == 4 && wave == level.totalWaves && i == zombiesInWave - 1) {
                type = ZombieType::Gargantuar;
            }

            level.spawns.push_back({ spawnTime, type, rowDist(rng_), wave });
            spawnTime += intraWaveGap(rng_);
        }
    }

    const float cardW = 92.f;
    const float cardH = 92.f;
    const float startX = topPanelRect_.left + 230.f;
    const float y = topPanelRect_.top + 14.f;
    for (size_t i = 0; i < level.availablePlants.size(); ++i) {
        plantCardRects_.push_back({ startX + i * (cardW + 10.f), y, cardW, cardH });
    }

    music_.stop();

    if (std::filesystem::exists("assets/audio/music/battle_theme.ogg") &&
        music_.openFromFile("assets/audio/music/battle_theme.ogg")) {
        music_.setLoop(true);
        music_.setVolume(gMusicVolume);
        music_.play();
    }

    state_ = ScreenState::Playing;
}

void Game::processEvents() {
    sf::Event event{};
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window_.close();
        }
        if (event.type == sf::Event::Resized) {
            if (!fullscreen_) {
                sf::FloatRect visibleArea(0.f, 0.f,
                    static_cast<float>(event.size.width),
                    static_cast<float>(event.size.height));
                window_.setView(sf::View(visibleArea));
                updateLayout(static_cast<float>(event.size.width), static_cast<float>(event.size.height));
            }
        }
        if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left) {
            resetVolumeInputState();
        }

        if (event.type == sf::Event::MouseMoved && state_ == ScreenState::Settings) {
            const sf::Vector2f mouse = window_.mapPixelToCoords({ event.mouseMove.x, event.mouseMove.y });

            if (gVolumeSliderDragging) {
                const auto volumeTrack = makeVolumeSliderTrack(minusVolumeButton_, plusVolumeButton_);
                masterVolume_ = volumeFromMouseX(mouse.x, volumeTrack);
            }

            if (gMusicSliderDragging) {
                const auto musicTrack = makeMusicSliderTrack(minusVolumeButton_, plusVolumeButton_);
                gMusicVolume = volumeFromMouseX(mouse.x, musicTrack);
                music_.setVolume(gMusicVolume);
            }
        }

        if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
            const sf::Vector2f mouse = window_.mapPixelToCoords({ event.mouseButton.x, event.mouseButton.y });
            switch (state_) {
            case ScreenState::LevelSelect:
                handleClickLevelSelect(mouse);
                break;
            case ScreenState::Settings:
                handleClickSettings(mouse);
                break;
            case ScreenState::Playing:
                handleClickPlaying(mouse);
                break;
            case ScreenState::Paused:
                handleClickPaused(mouse);
                break;
            case ScreenState::Win:
            case ScreenState::Lose:
                state_ = ScreenState::LevelSelect;
                if (std::filesystem::exists("assets/audio/music/menu_theme.ogg")) {
                    if (music_.openFromFile("assets/audio/music/menu_theme.ogg")) {
                        music_.setLoop(true);
                        music_.setVolume(gMusicVolume);
                        music_.play();
                    }
                }
                break;
            }
        }
        if (event.type == sf::Event::KeyPressed) {
            if (event.key.code == sf::Keyboard::F11 ||
                (event.key.code == sf::Keyboard::Enter && event.key.alt)) {
                toggleFullscreen();
                continue;
            }

            if (state_ == ScreenState::Playing) {
                if (event.key.code == sf::Keyboard::Dash || event.key.code == sf::Keyboard::Subtract) {
                    changeGameSpeed(-1);
                    playSfx("click");
                    continue;
                }

                if (event.key.code == sf::Keyboard::Equal || event.key.code == sf::Keyboard::Add) {
                    changeGameSpeed(+1);
                    playSfx("click");
                    continue;
                }
            }

            if (event.key.code == sf::Keyboard::Escape) {
                if (state_ == ScreenState::Playing) {
                    state_ = ScreenState::Paused;
                    playSfx("click");
                    clock_.restart();
                    continue;
                }
                if (state_ == ScreenState::Paused) {
                    state_ = ScreenState::Playing;
                    playSfx("click");
                    clock_.restart();
                    continue;
                }
                if (state_ == ScreenState::Settings) {
                    state_ = settingsReturnState_;
                    playSfx("click");
                    continue;
                }
            }
        }
    }
}

void Game::update(float dt) {
    switch (state_) {
    case ScreenState::LevelSelect:
        updateLevelSelect(dt);
        break;
    case ScreenState::Settings:
        updateSettings(dt);
        break;
    case ScreenState::Playing:
        updatePlaying(dt);
        break;
    case ScreenState::Paused:
    case ScreenState::Win:
    case ScreenState::Lose:
        break;
    }
}

void Game::updateLevelSelect(float) {}
void Game::updateSettings(float dt) {
    if (!gVolumeMinusHeld && !gVolumePlusHeld) {
        return;
    }

    gVolumeHoldDelayTimer += dt;
    if (gVolumeHoldDelayTimer < VolumeHoldStartDelay) {
        return;
    }

    gVolumeHoldRepeatTimer += dt;
    while (gVolumeHoldRepeatTimer >= VolumeHoldRepeatInterval) {
        gVolumeHoldRepeatTimer -= VolumeHoldRepeatInterval;

        if (gVolumeMinusHeld) {
            masterVolume_ = clampf(masterVolume_ - VolumeHoldStep, 0.f, 100.f);
        }
        else if (gVolumePlusHeld) {
            masterVolume_ = clampf(masterVolume_ + VolumeHoldStep, 0.f, 100.f);
        }

        music_.setVolume(gMusicVolume);
    }
}

void Game::updatePlaying(float dt) {
    const float simDt = dt * gameSpeedValue();

    levelTimer_ += simDt;
    passiveSunTimer_ += simDt;
    const auto& level = levels_[currentLevel_];

    while (passiveSunTimer_ >= 1.f) {
        passiveSunTimer_ -= 1.f;
        addSuns(1);
        //playSfx("sun");
    }

    while (nextSpawnIndex_ < level.spawns.size() && level.spawns[nextSpawnIndex_].time <= levelTimer_) {
        spawnZombie(level.spawns[nextSpawnIndex_]);
        currentWave_ = std::max(currentWave_, level.spawns[nextSpawnIndex_].wave);
        ++nextSpawnIndex_;
    }

    updatePlants(simDt);
    updateProjectiles(simDt);
    updateZombies(simDt);
    updateMowers(simDt);

    plants_.erase(std::remove_if(plants_.begin(), plants_.end(), [](const Plant& plant) {
        return !plant.alive;
        }), plants_.end());

    zombies_.erase(std::remove_if(zombies_.begin(), zombies_.end(), [&](const Zombie& zombie) {
        return !zombie.alive || zombie.x > gridRect_.left + gridRect_.width + 200.f;
        }), zombies_.end());

    projectiles_.erase(std::remove_if(projectiles_.begin(), projectiles_.end(), [&](const Projectile& projectile) {
        return projectile.x > gridRect_.left + gridRect_.width + 80.f;
        }), projectiles_.end());

    if (nextSpawnIndex_ >= level.spawns.size() && zombies_.empty()) {
        state_ = ScreenState::Win;
        music_.stop();
        playSfx("win");
        //if (std::filesystem::exists("assets/audio/music/menu_theme.ogg")) {
        //    if (music_.openFromFile("assets/audio/music/menu_theme.ogg")) {
        //        music_.setLoop(true);
        //        music_.setVolume(gMusicVolume);
        //        music_.play();
        //    }
        //}
    }
}

void Game::updateProjectiles(float dt) {
    for (auto& projectile : projectiles_) {
        projectile.x += projectile.vx * dt;
        projectile.traveled += projectile.vx * dt;
        if (projectile.lobbed) {
            const float t = clampf(projectile.traveled / std::max(projectile.maxArcDistance, 1.f), 0.f, 1.f);
            projectile.y = projectile.baseY - std::sin(t * PI) * 40.f;
        }

        for (auto& zombie : zombies_) {
            if (!zombie.alive || zombie.row != projectile.row) {
                continue;
            }
            if (std::abs((zombie.x - 30.f) - projectile.x) < 30.f) {
                zombie.health -= projectile.damage;
                projectile.x = gridRect_.left + gridRect_.width + 300.f;
                if (zombie.health <= 0.f) {
                    zombie.alive = false;
                    addSuns(25);
                }
                playSfx("hit");
                break;
            }
        }
    }
}

void Game::updatePlants(float dt) {
    for (auto& plant : plants_) {
        const auto& def = plantDef(plant.type);
        plant.attackTimer += dt;
        plant.sunTimer += dt;
        plant.specialTimer += dt;
        plant.animTimer += dt;

        const sf::Vector2f center = cellCenter(plant.row, plant.col);

        if (def.producesSun && plant.sunTimer >= def.sunCooldown) {
            plant.sunTimer = 0.f;
            addSuns(def.sunAmount);
            playSfx("sun");
        }

        if (plant.type == PlantType::PeaPod) {
            if (plant.specialTimer >= def.headGrowCooldown && plant.heads < def.maxHeads) {
                plant.specialTimer = 0.f;
                ++plant.heads;
            }
        }

        if (def.contactDamage && plant.attackTimer >= 0.8f) {
            plant.attackTimer = 0.f;
            for (auto& zombie : zombies_) {
                if (!zombie.alive || zombie.row != plant.row) {
                    continue;
                }
                if (std::abs(zombie.x - center.x) <= 60.f) {
                    zombie.health -= def.contactDamageAmount;
                    if (zombie.health <= 0.f) {
                        zombie.alive = false;
                        addSuns(25);
                    }
                }
            }
        }

        if (def.explosive && !plant.exploded && plant.specialTimer >= def.explosiveDelay) {
            plant.exploded = true;
            for (auto& zombie : zombies_) {
                if (!zombie.alive) {
                    continue;
                }
                const sf::Vector2f zombiePos(zombie.x, cellCenter(zombie.row, 0).y);
                const float dx = zombiePos.x - center.x;
                const float dy = zombiePos.y - center.y;
                if (std::sqrt(dx * dx + dy * dy) <= def.explosiveRadius) {
                    zombie.health -= def.damage;
                    if (zombie.health <= 0.f) {
                        zombie.alive = false;
                        addSuns(25);
                    }
                }
            }
            plant.alive = false;
            playSfx("boom");
            continue;
        }

        if (def.damage > 0.f && !def.explosive && plant.attackTimer >= def.attackCooldown && hasZombieAhead(plant.row, center.x, def.range)) {
            plant.attackTimer = 0.f;
            const int shots = (plant.type == PlantType::Repeater) ? 2 : plant.heads;
            for (int i = 0; i < shots; ++i) {
                Projectile p;
                p.row = plant.row;
                p.x = center.x + 18.f + i * 8.f;
                p.y = center.y - (shots > 1 ? 8.f : 0.f) + i * 6.f;
                p.baseY = p.y;
                p.damage = def.damage;
                p.vx = def.shortRange ? 320.f : 270.f;
                p.lobbed = def.lobbed;
                p.maxArcDistance = def.lobbed ? 300.f : 1.f;
                p.textureName = (plant.type == PlantType::CabbagePult) ? "cabbage.png" : ((plant.type == PlantType::PuffShroom) ? "spore.png" : "pea.png");
                projectiles_.push_back(p);
            }
            playSfx("shoot");
        }
    }
}

void Game::updateZombies(float dt) {
    const float leftFailX = gridRect_.left - 75.f;

    for (auto& zombie : zombies_) {
        if (!zombie.alive) {
            continue;
        }
        zombie.attackTimer += dt;
        zombie.specialTimer += dt;
        zombie.animTimer += dt;
        const auto& def = zombieDef(zombie.type);

        const auto plantIdx = nearestPlantForZombie(zombie);
        if (plantIdx.has_value()) {
            Plant& plant = plants_[*plantIdx];
            const float plantX = cellCenter(plant.row, plant.col).x;
            if (zombie.x <= plantX + 38.f) {
                if (zombie.attackTimer >= def.attackCooldown) {
                    zombie.attackTimer = 0.f;
                    plant.health -= def.damage;
                    if (plant.health <= 0.f) {
                        plant.alive = false;
                    }
                    playSfx("hit");
                }
            }
            else {
                zombie.x -= def.speed * dt;
            }
        }
        else {
            zombie.x -= def.speed * dt;
        }

        if (def.stealsSun && zombie.specialTimer >= def.stealCooldown) {
            zombie.specialTimer = 0.f;
            addSuns(-def.stealAmount);
        }

        if (zombie.x < leftFailX) {
            auto& mower = mowers_[zombie.row];
            if (!mower.used && !mower.active) {
                mower.active = true;
                mower.used = true;
                playSfx("mower");
            }
            else {
                state_ = ScreenState::Lose;
                music_.stop();
                playSfx("lose");
                //if (std::filesystem::exists("assets/audio/music/menu_theme.ogg")) {
                //    if (music_.openFromFile("assets/audio/music/menu_theme.ogg")) {
                //        music_.setLoop(true);
                //        music_.setVolume(gMusicVolume);
                //        music_.play();
                //    }
                //}
                return;
            }
        }

        if (zombie.health <= 0.f) {
            zombie.alive = false;
            addSuns(25);
        }
    }
}

void Game::updateMowers(float dt) {
    for (auto& mower : mowers_) {
        if (!mower.active) {
            continue;
        }
        mower.x += 420.f * dt;
        for (auto& zombie : zombies_) {
            if (!zombie.alive || zombie.row != mower.row) {
                continue;
            }
            if (std::abs(zombie.x - mower.x) < 55.f) {
                zombie.alive = false;
                addSuns(25);
            }
        }
        if (mower.x > gridRect_.left + gridRect_.width + 120.f) {
            mower.active = false;
        }
    }
}

void Game::spawnZombie(const SpawnEvent& event) {
    Zombie zombie;
    zombie.type = event.type;
    zombie.row = event.row;
    zombie.x = gridRect_.left + gridRect_.width + 40.f;
    zombie.health = zombieDef(event.type).maxHealth;
    zombies_.push_back(zombie);
}

void Game::render() {
    window_.clear(sf::Color(20, 20, 20));
    switch (state_) {
    case ScreenState::LevelSelect:
        renderLevelSelect();
        break;
    case ScreenState::Settings:
        renderSettings();
        break;
    case ScreenState::Playing:
        renderPlaying();
        break;
    case ScreenState::Paused:
        renderPaused();
        break;
    case ScreenState::Win:
        renderEndScreen(true);
        break;
    case ScreenState::Lose:
        renderEndScreen(false);
        break;
    }
    window_.display();
}

void Game::renderLevelSelect() {
    const sf::FloatRect fullRect(0.f, 0.f, static_cast<float>(window_.getSize().x), static_cast<float>(window_.getSize().y));
    drawSpriteOrFallback(window_, "menu_bg", levelTextureFolder("menu_background.png"), fullRect, sf::Color(50, 90, 60));

    drawCenteredText("Курсовая игра в стиле Plants vs Zombies", 34, { fullRect.width * 0.5f, 60.f }, sf::Color::White);
    drawCenteredText("Выбери один из 5 открытых уровней", 22, { fullRect.width * 0.5f, 100.f }, sf::Color(240, 240, 220));

    for (size_t i = 0; i < levelButtons_.size(); ++i) {
        sf::RectangleShape button({ levelButtons_[i].width, levelButtons_[i].height });
        button.setPosition(levelButtons_[i].left, levelButtons_[i].top);
        button.setFillColor(sf::Color(32, 64, 44, 210));
        button.setOutlineThickness(3.f);
        button.setOutlineColor(sf::Color(180, 220, 180));
        window_.draw(button);
        drawCenteredText(levels_[i].name, 26, { levelButtons_[i].left + levelButtons_[i].width * 0.5f, levelButtons_[i].top + 34.f });
        drawCenteredText(levels_[i].subtitle, 18, { levelButtons_[i].left + levelButtons_[i].width * 0.5f, levelButtons_[i].top + 78.f }, sf::Color(230, 230, 200));
    }

    sf::RectangleShape button({ settingsButton_.width, settingsButton_.height });
    button.setPosition(settingsButton_.left, settingsButton_.top);
    button.setFillColor(sf::Color(60, 60, 95, 220));
    button.setOutlineThickness(2.f);
    button.setOutlineColor(sf::Color::White);
    window_.draw(button);
    drawCenteredText("Настройки", 22, { settingsButton_.left + settingsButton_.width * 0.5f, settingsButton_.top + 28.f });
}

void Game::renderSettings() {
    const sf::FloatRect fullRect(0.f, 0.f, static_cast<float>(window_.getSize().x), static_cast<float>(window_.getSize().y));
    drawSpriteOrFallback(window_, "settings_bg", levelTextureFolder("settings_background.png"), fullRect, sf::Color(28, 32, 50));

    drawCenteredText("Настройки", 36, { fullRect.width * 0.5f, 80.f });

    for (const auto& rect : { minusVolumeButton_, plusVolumeButton_, prevResolutionButton_, nextResolutionButton_, fullscreenToggleButton_, backButton_, applyButton_ }) {
        sf::RectangleShape button({ rect.width, rect.height });
        button.setPosition(rect.left, rect.top);
        button.setFillColor(sf::Color(80, 90, 120, 220));
        button.setOutlineThickness(2.f);
        button.setOutlineColor(sf::Color::White);
        window_.draw(button);
    }

    drawText("Громкость", 28, { 80.f, 225.f });
    const auto volumeTrack = makeVolumeSliderTrack(minusVolumeButton_, plusVolumeButton_);

    sf::RectangleShape volumeTrackBg({ volumeTrack.width, volumeTrack.height });
    volumeTrackBg.setPosition(volumeTrack.left, volumeTrack.top);
    volumeTrackBg.setFillColor(sf::Color(70, 80, 100, 220));
    volumeTrackBg.setOutlineThickness(1.f);
    volumeTrackBg.setOutlineColor(sf::Color::White);
    window_.draw(volumeTrackBg);

    sf::RectangleShape volumeTrackFill({
        volumeTrack.width * (clampf(masterVolume_, 0.f, 100.f) / 100.f),
        volumeTrack.height
        });
    volumeTrackFill.setPosition(volumeTrack.left, volumeTrack.top);
    volumeTrackFill.setFillColor(sf::Color(180, 220, 255, 230));
    window_.draw(volumeTrackFill);

    sf::CircleShape volumeKnob(10.f);
    volumeKnob.setOrigin(10.f, 10.f);
    volumeKnob.setPosition(knobCenterX(masterVolume_, volumeTrack), volumeTrack.top + volumeTrack.height * 0.5f);
    volumeKnob.setFillColor(sf::Color(235, 240, 255));
    volumeKnob.setOutlineThickness(2.f);
    volumeKnob.setOutlineColor(sf::Color(40, 50, 70));
    window_.draw(volumeKnob);
    drawCenteredText("-", 30, { minusVolumeButton_.left + 22.f, minusVolumeButton_.top + 20.f });
    drawCenteredText("+", 30, { plusVolumeButton_.left + 22.f, plusVolumeButton_.top + 20.f });
    drawCenteredText(std::to_string(static_cast<int>(std::round(masterVolume_))), 22,
        { volumeTrack.left + volumeTrack.width * 0.5f + 10.f, volumeTrack.top - 18.f });

    drawText("Музыка", 28, { 80.f, 297.f });

    const auto musicTrack = makeMusicSliderTrack(minusVolumeButton_, plusVolumeButton_);

    sf::RectangleShape musicTrackBg({ musicTrack.width, musicTrack.height });
    musicTrackBg.setPosition(musicTrack.left, musicTrack.top);
    musicTrackBg.setFillColor(sf::Color(70, 80, 100, 220));
    musicTrackBg.setOutlineThickness(1.f);
    musicTrackBg.setOutlineColor(sf::Color::White);
    window_.draw(musicTrackBg);

    sf::RectangleShape musicTrackFill({
        musicTrack.width * (clampf(gMusicVolume, 0.f, 100.f) / 100.f),
        musicTrack.height
        });
    musicTrackFill.setPosition(musicTrack.left, musicTrack.top);
    musicTrackFill.setFillColor(sf::Color(255, 210, 140, 230));
    window_.draw(musicTrackFill);

    sf::CircleShape musicKnob(10.f);
    musicKnob.setOrigin(10.f, 10.f);
    musicKnob.setPosition(knobCenterX(gMusicVolume, musicTrack), musicTrack.top + musicTrack.height * 0.5f);
    musicKnob.setFillColor(sf::Color(255, 240, 220));
    musicKnob.setOutlineThickness(2.f);
    musicKnob.setOutlineColor(sf::Color(70, 50, 30));
    window_.draw(musicKnob);

    drawCenteredText(std::to_string(static_cast<int>(std::round(gMusicVolume))), 22,
        { musicTrack.left + musicTrack.width * 0.5f + 10.f, musicTrack.top - 18.f });

    drawText("Разрешение", 28, { 80.f, 395.f });
    drawCenteredText("<", 30, { prevResolutionButton_.left + 22.f, prevResolutionButton_.top + 20.f });
    drawCenteredText(
        std::to_string(resolutions_[resolutionIndex_].x) + " x " + std::to_string(resolutions_[resolutionIndex_].y),
        28,
        { 430.f, 412.f });
    drawCenteredText(">", 30, { nextResolutionButton_.left + 22.f, nextResolutionButton_.top + 20.f });

    drawText("Экран", 28, { 80.f, 495.f });
    drawCenteredText(fullscreen_ ? "Полный экран: ВКЛ" : "Полный экран: ВЫКЛ", 24, { fullscreenToggleButton_.left + fullscreenToggleButton_.width * 0.5f, fullscreenToggleButton_.top + 27.f });
    drawText("F11 / Alt+Enter — быстрое переключение", 18, { 80.f, 565.f }, sf::Color(220, 230, 240));

    drawCenteredText("Назад", 22, { backButton_.left + backButton_.width * 0.5f, backButton_.top + 28.f });
    drawCenteredText("Применить", 22, { applyButton_.left + applyButton_.width * 0.5f, applyButton_.top + 28.f });
}

void Game::renderPlaying() {
    const auto& level = levels_[currentLevel_];
    if (plantCardRects_.size() != level.availablePlants.size()) {
        updateLayout(static_cast<float>(window_.getSize().x), static_cast<float>(window_.getSize().y));
    }
    const sf::FloatRect fullRect(0.f, 0.f, static_cast<float>(window_.getSize().x), static_cast<float>(window_.getSize().y));
    drawSpriteOrFallback(window_, level.backgroundTexture, levelTextureFolder(level.backgroundTexture), fullRect, sf::Color(50, 100, 50));

    sf::RectangleShape panel({ topPanelRect_.width, topPanelRect_.height });
    panel.setPosition(topPanelRect_.left, topPanelRect_.top);
    panel.setFillColor(sf::Color(20, 40, 20, 200));
    panel.setOutlineThickness(2.f);
    panel.setOutlineColor(sf::Color(220, 240, 210));
    window_.draw(panel);

    sf::Color gridBgColor(70, 110, 70, 40);
    sf::Color cellA(120, 180, 100, 18);
    sf::Color cellB(90, 150, 90, 12);
    sf::Color gridOutline(220, 255, 220, 80);

    switch (currentLevel_) {
    case 0:
    case 1:
        gridBgColor = sf::Color(70, 120, 70, 32);
        cellA = sf::Color(130, 190, 110, 16);
        cellB = sf::Color(95, 155, 95, 10);
        gridOutline = sf::Color(220, 255, 220, 70);
        break;
    case 2:
        gridBgColor = sf::Color(140, 120, 70, 30);
        cellA = sf::Color(170, 140, 85, 14);
        cellB = sf::Color(145, 120, 75, 10);
        gridOutline = sf::Color(230, 210, 160, 65);
        break;
    case 3:
        gridBgColor = sf::Color(120, 145, 90, 28);
        cellA = sf::Color(145, 180, 110, 14);
        cellB = sf::Color(120, 155, 95, 10);
        gridOutline = sf::Color(220, 240, 190, 60);
        break;
    case 4:
        gridBgColor = sf::Color(150, 140, 90, 26);
        cellA = sf::Color(180, 170, 110, 12);
        cellB = sf::Color(150, 145, 95, 8);
        gridOutline = sf::Color(235, 225, 175, 55);
        break;
    }

    sf::RectangleShape gridBg({ gridRect_.width, gridRect_.height });
    gridBg.setPosition(gridRect_.left, gridRect_.top);
    gridBg.setFillColor(gridBgColor);
    gridBg.setOutlineThickness(2.f);
    gridBg.setOutlineColor(gridOutline);
    window_.draw(gridBg);

    for (int row = 0; row < Rows; ++row) {
        for (int col = 0; col < Cols; ++col) {
            const auto rect = cellBounds(row, col);
            sf::RectangleShape cell({ rect.width - 2.f, rect.height - 2.f });
            cell.setPosition(rect.left + 1.f, rect.top + 1.f);
            cell.setFillColor(((row + col) % 2 == 0) ? cellA : cellB);
            cell.setOutlineThickness(1.f);
            cell.setOutlineColor(sf::Color(gridOutline.r, gridOutline.g, gridOutline.b, static_cast<sf::Uint8>(gridOutline.a * 0.55f)));
            window_.draw(cell);
        }
    }

    drawText("Солнца: " + std::to_string(suns_), 28, { topPanelRect_.left + 20.f, topPanelRect_.top + 18.f }, sf::Color(255, 240, 120));
    drawText("Волна: " + std::to_string(currentWave_) + " / " + std::to_string(level.totalWaves), 28, { topPanelRect_.left + 20.f, topPanelRect_.top + 56.f });
    drawText(level.subtitle, 22, { topPanelRect_.left + 20.f, topPanelRect_.top + 90.f }, sf::Color(220, 230, 230));

    for (size_t i = 0; i < level.availablePlants.size(); ++i) {
        const PlantType type = level.availablePlants[i];
        const auto& def = plantDef(type);
        const auto& rect = plantCardRects_[i];
        sf::RectangleShape card({ rect.width, rect.height });
        card.setPosition(rect.left, rect.top);
        const bool selected = selectedPlantType_.has_value() && *selectedPlantType_ == type;
        card.setFillColor(selected ? sf::Color(180, 210, 140, 240) : sf::Color(220, 220, 180, 220));
        card.setOutlineThickness(2.f);
        card.setOutlineColor(suns_ >= def.cost ? sf::Color::Black : sf::Color(140, 40, 40));
        window_.draw(card);

        drawSpriteOrFallback(window_, def.textureName, plantTexturePath(def.textureName), { rect.left + 18.f, rect.top + 6.f, 56.f, 50.f }, def.color, 0.f, true, levelTimer_ + static_cast<float>(i));
        drawCenteredText(def.name, 12, { rect.left + rect.width * 0.5f, rect.top + 65.f }, sf::Color::Black);
        drawCenteredText(std::to_string(def.cost), 14, { rect.left + rect.width * 0.5f, rect.top + 82.f }, sf::Color::Black);
    }

    const auto speedMinusRect = speedMinusButtonRect(plantCardRects_, topPanelRect_);
    const auto speedValueBox = speedValueRect(plantCardRects_, topPanelRect_);
    const auto speedPlusRect = speedPlusButtonRect(plantCardRects_, topPanelRect_);

    sf::RectangleShape speedMinus({ speedMinusRect.width, speedMinusRect.height });
    speedMinus.setPosition(speedMinusRect.left, speedMinusRect.top);
    speedMinus.setFillColor(sf::Color(80, 90, 120, 220));
    speedMinus.setOutlineThickness(2.f);
    speedMinus.setOutlineColor(sf::Color::White);
    window_.draw(speedMinus);

    sf::RectangleShape speedValue({ speedValueBox.width, speedValueBox.height });
    speedValue.setPosition(speedValueBox.left, speedValueBox.top);
    speedValue.setFillColor(sf::Color(220, 220, 180, 220));
    speedValue.setOutlineThickness(2.f);
    speedValue.setOutlineColor(sf::Color::Black);
    window_.draw(speedValue);

    sf::RectangleShape speedPlus({ speedPlusRect.width, speedPlusRect.height });
    speedPlus.setPosition(speedPlusRect.left, speedPlusRect.top);
    speedPlus.setFillColor(sf::Color(80, 90, 120, 220));
    speedPlus.setOutlineThickness(2.f);
    speedPlus.setOutlineColor(sf::Color::White);
    window_.draw(speedPlus);

    drawCenteredText("-", 26, { speedMinusRect.left + speedMinusRect.width * 0.5f, speedMinusRect.top + speedMinusRect.height * 0.5f + 1.f });
    drawCenteredText(gameSpeedLabel(), 18, { speedValueBox.left + speedValueBox.width * 0.5f, speedValueBox.top + speedValueBox.height * 0.5f + 1.f }, sf::Color::Black);
    drawCenteredText("+", 26, { speedPlusRect.left + speedPlusRect.width * 0.5f, speedPlusRect.top + speedPlusRect.height * 0.5f + 1.f });
    drawCenteredText("Скорость", 14, { speedValueBox.left + speedValueBox.width * 0.5f, speedValueBox.top + 48.f }, sf::Color(230, 235, 230));

    for (const auto& mower : mowers_) {
        const float cy = cellCenter(mower.row, 0).y;
        drawSpriteOrFallback(window_, level.mowerTexture, uiTexturePath(level.mowerTexture), { mower.x - 25.f, cy - 25.f, 50.f, 50.f }, mower.used ? sf::Color(170, 170, 170) : sf::Color(255, 255, 255));
    }

    for (const auto& plant : plants_) {
        const auto& def = plantDef(plant.type);
        const auto rect = cellBounds(plant.row, plant.col);
        const float pulse = 1.f + 0.04f * std::sin(plant.animTimer * 4.f);
        const float w = rect.width * 0.78f * pulse;
        const float h = rect.height * 0.78f * pulse;
        std::string plantTextureName = def.textureName;
        if (plant.type == PlantType::PeaPod) {
            plantTextureName = peaPodTextureName(plant.heads);
        }
        drawSpriteOrFallback(window_, plantTextureName, plantTexturePath(plantTextureName), { rect.left + rect.width * 0.5f - w * 0.5f, rect.top + rect.height * 0.5f - h * 0.5f, w, h }, def.color, 0.f, true, plant.animTimer);

        if (plant.type == PlantType::PeaPod) {
            drawCenteredText(std::to_string(plant.heads) + " гол.", 14, { rect.left + rect.width * 0.5f, rect.top + rect.height - 10.f }, sf::Color::White);
        }

        sf::RectangleShape hp({ rect.width * (plant.health / plantDef(plant.type).maxHealth), 6.f });
        hp.setPosition(rect.left + 8.f, rect.top + rect.height - 8.f);
        hp.setFillColor(sf::Color(70, 240, 80));
        window_.draw(hp);
    }

    for (const auto& zombie : zombies_) {
        const auto& def = zombieDef(zombie.type);
        const auto cell = cellBounds(zombie.row, 0);
        const float bob = std::sin(zombie.animTimer * 7.f) * 4.f;
        drawSpriteOrFallback(window_, def.textureName, zombieTexturePath(def.textureName), { zombie.x - 35.f, cell.top + 10.f + bob, 70.f, cell.height - 20.f }, def.color, 0.f, true, zombie.animTimer);

        sf::RectangleShape hpBg({ 64.f, 6.f });
        hpBg.setPosition(zombie.x - 32.f, cell.top + 6.f);
        hpBg.setFillColor(sf::Color(40, 20, 20, 180));
        window_.draw(hpBg);

        sf::RectangleShape hp({ 64.f * (zombie.health / zombieDef(zombie.type).maxHealth), 6.f });
        hp.setPosition(zombie.x - 32.f, cell.top + 6.f);
        hp.setFillColor(sf::Color(220, 60, 60));
        window_.draw(hp);
    }

    for (const auto& projectile : projectiles_) {
        const sf::Color fallback = projectile.textureName == "cabbage.png" ? sf::Color(100, 170, 90) : (projectile.textureName == "spore.png" ? sf::Color(190, 150, 240) : sf::Color(90, 230, 90));
        drawSpriteOrFallback(window_, projectile.textureName, projectileTexturePath(projectile.textureName), { projectile.x - 12.f, projectile.y - 12.f, 24.f, 24.f }, fallback, projectile.lobbed ? projectile.traveled : 0.f);
    }

    const auto menuButton = playingMenuButtonRect(window_.getSize());
    sf::RectangleShape back({ menuButton.width, menuButton.height });
    back.setPosition(menuButton.left, menuButton.top);
    back.setFillColor(sf::Color(20, 30, 40, 200));
    back.setOutlineThickness(2.f);
    back.setOutlineColor(sf::Color::White);
    window_.draw(back);
    drawCenteredText("Меню", 20, { menuButton.left + menuButton.width * 0.5f, menuButton.top + 27.f });
}

void Game::renderPaused() {
    renderPlaying();

    sf::RectangleShape shade({ static_cast<float>(window_.getSize().x), static_cast<float>(window_.getSize().y) });
    shade.setFillColor(sf::Color(0, 0, 0, 140));
    window_.draw(shade);

    sf::RectangleShape panel({ pausePanelRect_.width, pausePanelRect_.height });
    panel.setPosition(pausePanelRect_.left, pausePanelRect_.top);
    panel.setFillColor(sf::Color(28, 45, 34, 235));
    panel.setOutlineThickness(3.f);
    panel.setOutlineColor(sf::Color(220, 240, 220));
    window_.draw(panel);

    drawCenteredText("Игра приостановлена", 34, { pausePanelRect_.left + pausePanelRect_.width * 0.5f, pausePanelRect_.top + 42.f });

    const std::array<std::pair<sf::FloatRect, std::string>, 4> buttons = { {
        {pauseResumeButton_, "Возобновить игру"},
        {pauseMenuButton_, "Выйти в главное меню"},
        {pauseSettingsButton_, "Настройки"},
        {pauseExitButton_, "Выход из приложения"}
    } };

    for (const auto& [rect, label] : buttons) {
        sf::RectangleShape button({ rect.width, rect.height });
        button.setPosition(rect.left, rect.top);
        button.setFillColor(sf::Color(70, 90, 95, 225));
        button.setOutlineThickness(2.f);
        button.setOutlineColor(sf::Color::White);
        window_.draw(button);
        drawCenteredText(label, 22, { rect.left + rect.width * 0.5f, rect.top + rect.height * 0.5f });
    }

    drawCenteredText("Esc — возобновить", 18, { pausePanelRect_.left + pausePanelRect_.width * 0.5f, pausePanelRect_.top + pausePanelRect_.height - 22.f }, sf::Color(220, 230, 220));
}

void Game::renderEndScreen(bool won) {
    const sf::FloatRect fullRect(0.f, 0.f, static_cast<float>(window_.getSize().x), static_cast<float>(window_.getSize().y));
    drawSpriteOrFallback(window_, won ? "win_bg" : "lose_bg", levelTextureFolder(won ? "win_background.png" : "lose_background.png"), fullRect, won ? sf::Color(50, 120, 70) : sf::Color(110, 40, 40));

    drawCenteredText(won ? "Уровень пройден" : "Поражение", 42, { fullRect.width * 0.5f, fullRect.height * 0.5f - 20.f });
    drawCenteredText("Нажми в любом месте, чтобы вернуться к выбору уровня", 22, { fullRect.width * 0.5f, fullRect.height * 0.5f + 30.f });
}

void Game::handleClickLevelSelect(const sf::Vector2f& mouse) {
    for (size_t i = 0; i < levelButtons_.size(); ++i) {
        if (pointInRect(mouse, levelButtons_[i])) {
            playSfx("click");
            resetLevel(static_cast<int>(i));
            return;
        }
    }
    if (pointInRect(mouse, settingsButton_)) {
        playSfx("click");
        settingsReturnState_ = ScreenState::LevelSelect;
        state_ = ScreenState::Settings;
    }
}

//void Game::handleClickSettings(const sf::Vector2f& mouse) {
//    if (pointInRect(mouse, minusVolumeButton_)) {
//        masterVolume_ = clampf(masterVolume_ - 10.f, 0.f, 100.f);
//        music_.setVolume(gMusicVolume);
//        playSfx("click");
//    }
//    else if (pointInRect(mouse, plusVolumeButton_)) {
//        masterVolume_ = clampf(masterVolume_ + 10.f, 0.f, 100.f);
//        music_.setVolume(gMusicVolume);
//        playSfx("click");
//    }
//    else if (pointInRect(mouse, prevResolutionButton_)) {
//        resolutionIndex_ = (resolutionIndex_ - 1 + static_cast<int>(resolutions_.size())) % static_cast<int>(resolutions_.size());
//        playSfx("click");
//    }
//    else if (pointInRect(mouse, nextResolutionButton_)) {
//        resolutionIndex_ = (resolutionIndex_ + 1) % static_cast<int>(resolutions_.size());
//        playSfx("click");
//    }
//    else if (pointInRect(mouse, fullscreenToggleButton_)) {
//        fullscreen_ = !fullscreen_;
//        playSfx("click");
//    }
//    else if (pointInRect(mouse, applyButton_)) {
//        playSfx("click");
//        recreateWindow();
//    }
//    else if (pointInRect(mouse, backButton_)) {
//        playSfx("click");
//        state_ = settingsReturnState_;
//    }
//}

void Game::handleClickSettings(const sf::Vector2f& mouse) {
    const auto volumeTrack = makeVolumeSliderTrack(minusVolumeButton_, plusVolumeButton_);
    const sf::FloatRect volumeKnobRect{
        knobCenterX(masterVolume_, volumeTrack) - 12.f,
        volumeTrack.top - 10.f,
        24.f,
        28.f
    };
    const auto musicTrack = makeMusicSliderTrack(minusVolumeButton_, plusVolumeButton_);
    const auto musicKnobRect = makeMusicKnobRect(gMusicVolume, musicTrack);

    if (pointInRect(mouse, minusVolumeButton_)) {
        masterVolume_ = clampf(masterVolume_ - VolumeClickStep, 0.f, 100.f);
        music_.setVolume(gMusicVolume);
        gVolumeMinusHeld = true;
        gVolumePlusHeld = false;
        gVolumeSliderDragging = false;
        gVolumeHoldDelayTimer = 0.f;
        gVolumeHoldRepeatTimer = 0.f;
        playSfx("click");
    }
    else if (pointInRect(mouse, plusVolumeButton_)) {
        masterVolume_ = clampf(masterVolume_ + VolumeClickStep, 0.f, 100.f);
        music_.setVolume(gMusicVolume);
        gVolumePlusHeld = true;
        gVolumeMinusHeld = false;
        gVolumeSliderDragging = false;
        gVolumeHoldDelayTimer = 0.f;
        gVolumeHoldRepeatTimer = 0.f;
        playSfx("click");
    }
    else if (pointInRect(mouse, volumeTrack) || pointInRect(mouse, volumeKnobRect)) {
        masterVolume_ = volumeFromMouseX(mouse.x, volumeTrack);
        gVolumeSliderDragging = true;
        gMusicSliderDragging = false;
        gVolumeMinusHeld = false;
        gVolumePlusHeld = false;
    }
    else if (pointInRect(mouse, musicTrack) || pointInRect(mouse, musicKnobRect)) {
        gMusicVolume = volumeFromMouseX(mouse.x, musicTrack);
        music_.setVolume(gMusicVolume);
        gMusicSliderDragging = true;
        gVolumeMinusHeld = false;
        gVolumePlusHeld = false;
        gVolumeSliderDragging = false;
    }
    else if (pointInRect(mouse, prevResolutionButton_)) {
        resetVolumeInputState();
        resolutionIndex_ = (resolutionIndex_ - 1 + static_cast<int>(resolutions_.size())) % static_cast<int>(resolutions_.size());
        playSfx("click");
    }
    else if (pointInRect(mouse, nextResolutionButton_)) {
        resetVolumeInputState();
        resolutionIndex_ = (resolutionIndex_ + 1) % static_cast<int>(resolutions_.size());
        playSfx("click");
    }
    else if (pointInRect(mouse, fullscreenToggleButton_)) {
        resetVolumeInputState();
        fullscreen_ = !fullscreen_;
        playSfx("click");
    }
    else if (pointInRect(mouse, applyButton_)) {
        resetVolumeInputState();
        playSfx("click");
        recreateWindow();
    }
    else if (pointInRect(mouse, backButton_)) {
        resetVolumeInputState();
        playSfx("click");
        state_ = settingsReturnState_;
    }
}

void Game::handleClickPaused(const sf::Vector2f& mouse) {
    if (pointInRect(mouse, pauseResumeButton_)) {
        playSfx("click");
        state_ = ScreenState::Playing;
        clock_.restart();
        return;
    }
    if (pointInRect(mouse, pauseMenuButton_)) {
        playSfx("click");
        state_ = ScreenState::LevelSelect;
        if (std::filesystem::exists("assets/audio/music/menu_theme.ogg")) {
            if (music_.openFromFile("assets/audio/music/menu_theme.ogg")) {
                music_.setLoop(true);
                music_.setVolume(gMusicVolume);
                music_.play();
            }
        }
        return;
    }
    if (pointInRect(mouse, pauseSettingsButton_)) {
        playSfx("click");
        settingsReturnState_ = ScreenState::Paused;
        state_ = ScreenState::Settings;
        return;
    }
    if (pointInRect(mouse, pauseExitButton_)) {
        playSfx("click");
        window_.close();
    }
}

void Game::handleClickPlaying(const sf::Vector2f& mouse) {
    if (pointInRect(mouse, playingMenuButtonRect(window_.getSize()))) {
        playSfx("click");
        state_ = ScreenState::LevelSelect;
        if (std::filesystem::exists("assets/audio/music/menu_theme.ogg")) {
            if (music_.openFromFile("assets/audio/music/menu_theme.ogg")) {
                music_.setLoop(true);
                music_.setVolume(gMusicVolume);
                music_.play();
            }
        }
        return;
    }

    const auto speedMinusRect = speedMinusButtonRect(plantCardRects_, topPanelRect_);
    const auto speedPlusRect = speedPlusButtonRect(plantCardRects_, topPanelRect_);

    if (pointInRect(mouse, speedMinusRect)) {
        changeGameSpeed(-1);
        playSfx("click");
        return;
    }

    if (pointInRect(mouse, speedPlusRect)) {
        changeGameSpeed(+1);
        playSfx("click");
        return;
    }

    const auto& level = levels_[currentLevel_];
    for (size_t i = 0; i < plantCardRects_.size(); ++i) {
        if (pointInRect(mouse, plantCardRects_[i])) {
            selectedPlantType_ = level.availablePlants[i];
            playSfx("click");
            return;
        }
    }

    if (!pointInRect(mouse, gridRect_)) {
        return;
    }

    const float cellW = gridRect_.width / static_cast<float>(Cols);
    const float cellH = gridRect_.height / static_cast<float>(Rows);
    const int col = static_cast<int>((mouse.x - gridRect_.left) / cellW);
    const int row = static_cast<int>((mouse.y - gridRect_.top) / cellH);
    if (row >= 0 && row < Rows && col >= 0 && col < Cols) {
        tryPlacePlant(row, col);
    }
}

void Game::tryPlacePlant(int row, int col) {
    if (!selectedPlantType_.has_value()) {
        return;
    }
    if (plantIndexAt(row, col).has_value()) {
        return;
    }

    const auto& def = plantDef(*selectedPlantType_);
    if (suns_ < def.cost) {
        return;
    }

    suns_ -= def.cost;
    Plant plant;
    plant.type = *selectedPlantType_;
    plant.row = row;
    plant.col = col;
    plant.health = def.maxHealth;
    plant.specialTimer = 0.f;
    plants_.push_back(plant);
    playSfx("plant");
}

sf::FloatRect Game::cellBounds(int row, int col) const {
    const float cellW = gridRect_.width / static_cast<float>(Cols);
    const float cellH = gridRect_.height / static_cast<float>(Rows);
    return { gridRect_.left + col * cellW, gridRect_.top + row * cellH, cellW, cellH };
}

sf::Vector2f Game::cellCenter(int row, int col) const {
    const auto rect = cellBounds(row, col);
    return { rect.left + rect.width * 0.5f, rect.top + rect.height * 0.5f };
}

std::optional<size_t> Game::plantIndexAt(int row, int col) {
    for (size_t i = 0; i < plants_.size(); ++i) {
        if (plants_[i].alive && plants_[i].row == row && plants_[i].col == col) {
            return i;
        }
    }
    return std::nullopt;
}

bool Game::hasZombieAhead(int row, float x, float range) const {
    return firstZombieAhead(row, x, range).has_value();
}

std::optional<size_t> Game::firstZombieAhead(int row, float x, float range) const {
    float bestX = 1e9f;
    std::optional<size_t> best;
    for (size_t i = 0; i < zombies_.size(); ++i) {
        const auto& zombie = zombies_[i];
        if (!zombie.alive || zombie.row != row || zombie.x < x) {
            continue;
        }
        if (zombie.x - x > range) {
            continue;
        }
        if (zombie.x < bestX) {
            bestX = zombie.x;
            best = i;
        }
    }
    return best;
}

std::optional<size_t> Game::nearestPlantForZombie(const Zombie& zombie) const {
    float bestX = -1.f;
    std::optional<size_t> best;
    for (size_t i = 0; i < plants_.size(); ++i) {
        const auto& plant = plants_[i];
        if (!plant.alive || plant.row != zombie.row) {
            continue;
        }
        const float px = cellCenter(plant.row, plant.col).x;
        if (px <= zombie.x && px > bestX) {
            bestX = px;
            best = i;
        }
    }
    return best;
}

const PlantDefinition& Game::plantDef(PlantType type) const {
    return plantDefinitions_.at(type);
}

const ZombieDefinition& Game::zombieDef(ZombieType type) const {
    return zombieDefinitions_.at(type);
}

bool Game::loadTextureIfNeeded(const std::string& key, const std::string& path) {
    if (textures_.find(key) != textures_.end()) {
        return true;
    }
    if (!std::filesystem::exists(path)) {
        return false;
    }
    sf::Texture texture;
    if (!texture.loadFromFile(path)) {
        return false;
    }
    texture.setSmooth(true);
    textures_[key] = std::move(texture);
    return true;
}

const sf::Texture* Game::getTexture(const std::string& key, const std::string& path) {
    if (loadTextureIfNeeded(key, path)) {
        return &textures_.at(key);
    }
    return nullptr;
}

void Game::drawSpriteOrFallback(sf::RenderTarget& target,
    const std::string& key,
    const std::string& path,
    const sf::FloatRect& rect,
    const sf::Color& fallbackColor,
    float rotation,
    bool pulse,
    float pulseTime) const {
    auto* self = const_cast<Game*>(this);
    const sf::Texture* texture = self->getTexture(key, path);
    if (texture) {
        sf::Sprite sprite(*texture);
        const auto size = texture->getSize();
        if (size.x > 0 && size.y > 0) {
            sprite.setScale(rect.width / static_cast<float>(size.x), rect.height / static_cast<float>(size.y));
        }
        sprite.setPosition(rect.left, rect.top);
        sprite.setRotation(rotation);
        if (pulse) {
            const float a = 230.f + std::sin(pulseTime * 6.f) * 25.f;
            sprite.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(clampf(a, 180.f, 255.f))));
        }
        target.draw(sprite);
    }
    else {
        sf::RectangleShape shape({ rect.width, rect.height });
        shape.setPosition(rect.left, rect.top);
        shape.setFillColor(fallbackColor);
        shape.setOutlineThickness(2.f);
        shape.setOutlineColor(sf::Color::Black);
        shape.setRotation(rotation);
        if (pulse) {
            const float scale = 1.f + std::sin(pulseTime * 6.f) * 0.03f;
            shape.setScale(scale, scale);
            shape.setOrigin(rect.width * 0.5f, rect.height * 0.5f);
            shape.setPosition(rect.left + rect.width * 0.5f, rect.top + rect.height * 0.5f);
        }
        target.draw(shape);
    }
}

void Game::drawCenteredText(const std::string& text, unsigned int size, const sf::Vector2f& pos, const sf::Color& color) {
    if (!fontLoaded_) {
        return;
    }
    sf::Text drawable;
    drawable.setFont(font_);
    drawable.setString(sf::String::fromUtf8(text.begin(), text.end()));
    drawable.setCharacterSize(size);
    drawable.setFillColor(color);
    const auto bounds = drawable.getLocalBounds();
    drawable.setOrigin(bounds.left + bounds.width * 0.5f, bounds.top + bounds.height * 0.5f);
    drawable.setPosition(pos);
    window_.draw(drawable);
}

void Game::drawText(const std::string& text, unsigned int size, const sf::Vector2f& pos, const sf::Color& color) {
    if (!fontLoaded_) {
        return;
    }
    sf::Text drawable;
    drawable.setFont(font_);
    drawable.setString(sf::String::fromUtf8(text.begin(), text.end()));
    drawable.setCharacterSize(size);
    drawable.setFillColor(color);
    drawable.setPosition(pos);
    window_.draw(drawable);
}

//void Game::playSfx(const std::string& name) {
//    const auto it = soundBuffers_.find(name);
//    if (it == soundBuffers_.end()) {
//        return;
//    }
//    soundPool_.emplace_back();
//    soundPool_.back().setBuffer(it->second);
//    soundPool_.back().setVolume(masterVolume_);
//    soundPool_.back().play();
//
//    soundPool_.erase(std::remove_if(soundPool_.begin(), soundPool_.end(), [](const sf::Sound& sound) {
//        return sound.getStatus() == sf::Sound::Stopped;
//        }), soundPool_.end());
//}

//void Game::playSfx(const std::string& name) {
//    const auto it = soundBuffers_.find(name);
//    if (it == soundBuffers_.end()) {
//        return;
//    }
//
//    soundPool_.erase(
//        std::remove_if(soundPool_.begin(), soundPool_.end(),
//            [](const sf::Sound& sound) {
//                return sound.getStatus() == sf::Sound::Stopped;
//            }),
//        soundPool_.end()
//    );
//
//    soundPool_.emplace_back();
//    auto& sound = soundPool_.back();
//    sound.setBuffer(it->second);
//    sound.setVolume(masterVolume_);
//    sound.play();
//}

void Game::playSfx(const std::string& name) {
    const auto it = soundBuffers_.find(name);
    if (it == soundBuffers_.end()) {
        return;
    }

    for (auto iter = soundPool_.begin(); iter != soundPool_.end(); ) {
        if (iter->getStatus() == sf::Sound::Stopped) {
            iter = soundPool_.erase(iter);
        }
        else {
            ++iter;
        }
    }

    soundPool_.emplace_back();
    auto& sound = soundPool_.back();
    sound.setBuffer(it->second);
    sound.setVolume(masterVolume_);
    sound.play();
}