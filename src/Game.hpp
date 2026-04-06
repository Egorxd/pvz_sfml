#pragma once

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <array>
#include <filesystem>
#include <map>
#include <optional>
#include <random>
#include <string>
#include <vector>
#include <deque>

enum class ScreenState {
    LevelSelect,
    Settings,
    Playing,
    Paused,
    Win,
    Lose
};

enum class PlantType {
    Peashooter,
    WallNut,
    Sunflower,
    Repeater,
    CherryBomb,
    TallNut,
    PeaPod,
    CabbagePult,
    Endurian,
    SunShroom,
    PuffShroom
};

enum class ZombieType {
    Basic,
    Football,
    Flag,
    Cone,
    Bucket,
    Gargantuar,
    Ra,
    Imp
};

struct PlantDefinition {
    std::string name;
    int cost = 0;
    float maxHealth = 100.f;
    float damage = 0.f;
    float attackCooldown = 1.f;
    float range = 2000.f;
    bool producesSun = false;
    float sunCooldown = 6.f;
    int sunAmount = 25;
    bool explosive = false;
    float explosiveDelay = 0.6f;
    float explosiveRadius = 160.f;
    bool isBarrier = false;
    bool lobbed = false;
    bool shortRange = false;
    bool contactDamage = false;
    float contactDamageAmount = 0.f;
    int maxHeads = 1;
    float headGrowCooldown = 8.f;
    sf::Color color;
    std::string textureName;
};

struct ZombieDefinition {
    std::string name;
    float maxHealth = 100.f;
    float speed = 18.f;
    float damage = 18.f;
    float attackCooldown = 1.0f;
    bool stealsSun = false;
    float stealCooldown = 7.f;
    int stealAmount = 15;
    sf::Color color;
    std::string textureName;
};

struct Plant {
    PlantType type;
    int row = 0;
    int col = 0;
    float health = 100.f;
    float attackTimer = 0.f;
    float sunTimer = 0.f;
    float specialTimer = 0.f;
    float animTimer = 0.f;
    int heads = 1;
    bool alive = true;
    bool exploded = false;
};

struct Zombie {
    ZombieType type;
    int row = 0;
    float x = 0.f;
    float health = 100.f;
    float attackTimer = 0.f;
    float specialTimer = 0.f;
    float animTimer = 0.f;
    bool alive = true;
};

struct Projectile {
    int row = 0;
    float x = 0.f;
    float y = 0.f;
    float vx = 260.f;
    float damage = 20.f;
    bool lobbed = false;
    float baseY = 0.f;
    float traveled = 0.f;
    float maxArcDistance = 240.f;
    std::string textureName;
};

struct Mower {
    int row = 0;
    float x = 0.f;
    bool active = false;
    bool used = false;
};

struct SpawnEvent {
    float time = 0.f;
    ZombieType type = ZombieType::Basic;
    int row = 0;
    int wave = 1;
};

struct LevelDefinition {
    std::string name;
    std::string subtitle;
    std::string backgroundTexture;
    std::string mowerTexture;
    std::vector<PlantType> availablePlants;
    std::vector<SpawnEvent> spawns;
    int totalWaves = 1;
};

class Game {
public:
    Game();
    void run();

private:
    static constexpr int Rows = 5;
    static constexpr int Cols = 9;
    static constexpr int MaxSuns = 9990;

    void recreateWindow();
    void updateLayout(float width, float height);
    void toggleFullscreen();
    void loadFont();
    void loadAudio();
    void buildDefinitions();
    void buildLevels();
    void resetLevel(int levelIndex);

    void processEvents();
    void update(float dt);
    void render();

    void updateLevelSelect(float dt);
    void updateSettings(float dt);
    void updatePlaying(float dt);
    void updateProjectiles(float dt);
    void updateZombies(float dt);
    void updatePlants(float dt);
    void updateMowers(float dt);
    void spawnZombie(const SpawnEvent& event);

    void renderLevelSelect();
    void renderSettings();
    void renderPlaying();
    void renderPaused();
    void renderEndScreen(bool won);

    void handleClickLevelSelect(const sf::Vector2f& mouse);
    void handleClickSettings(const sf::Vector2f& mouse);
    void handleClickPlaying(const sf::Vector2f& mouse);
    void handleClickPaused(const sf::Vector2f& mouse);
    void tryPlacePlant(int row, int col);

    sf::FloatRect cellBounds(int row, int col) const;
    sf::Vector2f cellCenter(int row, int col) const;
    std::optional<size_t> plantIndexAt(int row, int col);
    bool hasZombieAhead(int row, float x, float range) const;
    std::optional<size_t> firstZombieAhead(int row, float x, float range) const;
    std::optional<size_t> nearestPlantForZombie(const Zombie& zombie) const;

    const PlantDefinition& plantDef(PlantType type) const;
    const ZombieDefinition& zombieDef(ZombieType type) const;

    bool loadTextureIfNeeded(const std::string& key, const std::string& path);
    const sf::Texture* getTexture(const std::string& key, const std::string& path);
    void drawSpriteOrFallback(sf::RenderTarget& target,
        const std::string& key,
        const std::string& path,
        const sf::FloatRect& rect,
        const sf::Color& fallbackColor,
        float rotation = 0.f,
        bool pulse = false,
        float pulseTime = 0.f) const;
    void drawCenteredText(const std::string& text,
        unsigned int size,
        const sf::Vector2f& pos,
        const sf::Color& color = sf::Color::White);
    void drawText(const std::string& text,
        unsigned int size,
        const sf::Vector2f& pos,
        const sf::Color& color = sf::Color::White);
    void playSfx(const std::string& name);
    void addSuns(int amount);

    sf::RenderWindow window_;
    sf::Clock clock_;
    ScreenState state_ = ScreenState::LevelSelect;
    ScreenState settingsReturnState_ = ScreenState::LevelSelect;

    std::vector<sf::Vector2u> resolutions_;
    int resolutionIndex_ = 0;
    bool fullscreen_ = false;
    float masterVolume_ = 70.f;

    sf::Font font_;
    bool fontLoaded_ = false;

    mutable std::map<std::string, sf::Texture> textures_;
    std::map<std::string, sf::SoundBuffer> soundBuffers_;
    std::deque<sf::Sound> soundPool_;
    sf::Music music_;

    std::map<PlantType, PlantDefinition> plantDefinitions_;
    std::map<ZombieType, ZombieDefinition> zombieDefinitions_;
    std::vector<LevelDefinition> levels_;

    int currentLevel_ = -1;
    float levelTimer_ = 0.f;
    size_t nextSpawnIndex_ = 0;
    int currentWave_ = 1;
    int suns_ = 200;
    float passiveSunTimer_ = 0.f;
    std::optional<PlantType> selectedPlantType_;

    std::vector<Plant> plants_;
    std::vector<Zombie> zombies_;
    std::vector<Projectile> projectiles_;
    std::array<Mower, Rows> mowers_{};

    sf::FloatRect gridRect_;
    sf::FloatRect topPanelRect_;
    std::vector<sf::FloatRect> levelButtons_;
    sf::FloatRect settingsButton_;
    sf::FloatRect backButton_;
    sf::FloatRect applyButton_;
    sf::FloatRect minusVolumeButton_;
    sf::FloatRect plusVolumeButton_;
    sf::FloatRect prevResolutionButton_;
    sf::FloatRect nextResolutionButton_;
    sf::FloatRect fullscreenToggleButton_;
    sf::FloatRect pausePanelRect_;
    sf::FloatRect pauseResumeButton_;
    sf::FloatRect pauseMenuButton_;
    sf::FloatRect pauseSettingsButton_;
    sf::FloatRect pauseExitButton_;
    std::vector<sf::FloatRect> plantCardRects_;

    std::mt19937 rng_;
};
