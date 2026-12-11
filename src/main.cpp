#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
enum class GhostMode : std::uint8_t {
    Cube,
    Ship,
    Ball,
    Ufo,
    Wave,
    Robot,
    Spider,
    Swing
};

struct GhostFrame {
    float x;
    float y;
    float rotation;
    float scaleX;
    float scaleY;
    bool flipX;
    bool flipY;
    GhostMode mode;
    std::uint32_t iconId;
    std::uint32_t primaryColor;
    std::uint32_t secondaryColor;
    std::uint32_t glowColor;
    bool glow;
};

struct GhostAppearance {
    std::uint32_t iconId = std::numeric_limits<std::uint32_t>::max();
    std::uint32_t primaryColor = std::numeric_limits<std::uint32_t>::max();
    std::uint32_t secondaryColor = std::numeric_limits<std::uint32_t>::max();
    std::uint32_t glowColor = std::numeric_limits<std::uint32_t>::max();
    GhostMode mode = GhostMode::Cube;
    bool glow = false;
};

constexpr std::uint32_t GHOST_FILE_MAGIC = 0x47535434;
constexpr std::uint32_t MAX_GHOST_RUNS = 1000;
constexpr std::uint32_t MAX_FRAMES_PER_RUN = 100000;
constexpr std::uint32_t MAX_TOTAL_FRAMES = 2000000;

GhostMode getGhostMode(PlayerObject* player) {
    if (player->m_isSpider) return GhostMode::Spider;
    if (player->m_isShip) return GhostMode::Ship;
    if (player->m_isBall) return GhostMode::Ball;
    if (player->m_isBird) return GhostMode::Ufo;
    if (player->m_isDart) return GhostMode::Wave;
    if (player->m_isRobot) return GhostMode::Robot;
    if (player->m_isSwing) return GhostMode::Swing;
    return GhostMode::Cube;
}

IconType getIconType(GhostMode mode) {
    switch (mode) {
        case GhostMode::Ship: return IconType::Ship;
        case GhostMode::Ball: return IconType::Ball;
        case GhostMode::Ufo: return IconType::Ufo;
        case GhostMode::Wave: return IconType::Wave;
        case GhostMode::Robot: return IconType::Robot;
        case GhostMode::Spider: return IconType::Spider;
        case GhostMode::Swing: return IconType::Swing;
        default: return IconType::Cube;
    }
}

int getIconId(GhostMode mode, GameManager* manager) {
    switch (mode) {
        case GhostMode::Ship: return manager->getPlayerShip();
        case GhostMode::Ball: return manager->getPlayerBall();
        case GhostMode::Ufo: return manager->getPlayerBird();
        case GhostMode::Wave: return manager->getPlayerDart();
        case GhostMode::Robot: return manager->getPlayerRobot();
        case GhostMode::Spider: return manager->getPlayerSpider();
        case GhostMode::Swing: return manager->getPlayerSwing();
        default: return manager->getPlayerFrame();
    }
}

std::string getGhostFilePath(GJGameLevel* level) {
    auto const levelID = level->m_levelID.value();
    return Mod::get()->getSaveDir().string() + "/ghosts_" +
        std::to_string(levelID) + ".bin";
}

std::vector<std::vector<GhostFrame>> loadGhostRuns(GJGameLevel* level) {
    std::vector<std::vector<GhostFrame>> runs;
    std::ifstream input(getGhostFilePath(level), std::ios::binary);
    if (!input) {
        return runs;
    }

    std::uint32_t magic = 0;
    std::uint32_t runCount = 0;
    input.read(reinterpret_cast<char*>(&magic), sizeof(magic));
    input.read(reinterpret_cast<char*>(&runCount), sizeof(runCount));
    if (!input || magic != GHOST_FILE_MAGIC || runCount > MAX_GHOST_RUNS) {
        log::warn("Ignoring invalid ghost data for level {}", level->m_levelID.value());
        return runs;
    }

    std::uint32_t totalFrames = 0;
    for (std::uint32_t i = 0; i < runCount; ++i) {
        std::uint32_t frameCount = 0;
        input.read(reinterpret_cast<char*>(&frameCount), sizeof(frameCount));
        if (!input || frameCount > MAX_FRAMES_PER_RUN ||
            totalFrames + frameCount > MAX_TOTAL_FRAMES) {
            log::warn("Ignoring invalid ghost frames for level {}", level->m_levelID.value());
            return {};
        }

        std::vector<GhostFrame> frames;
        frames.reserve(frameCount);
        for (std::uint32_t frame = 0; frame < frameCount; ++frame) {
            GhostFrame data{};
            std::uint8_t flipX = 0;
            std::uint8_t flipY = 0;
            std::uint8_t mode = 0;
            std::uint8_t glow = 0;
            input.read(reinterpret_cast<char*>(&data.x), sizeof(data.x));
            input.read(reinterpret_cast<char*>(&data.y), sizeof(data.y));
            input.read(reinterpret_cast<char*>(&data.rotation), sizeof(data.rotation));
            input.read(reinterpret_cast<char*>(&data.scaleX), sizeof(data.scaleX));
            input.read(reinterpret_cast<char*>(&data.scaleY), sizeof(data.scaleY));
            input.read(reinterpret_cast<char*>(&flipX), sizeof(flipX));
            input.read(reinterpret_cast<char*>(&flipY), sizeof(flipY));
            input.read(reinterpret_cast<char*>(&mode), sizeof(mode));
            input.read(reinterpret_cast<char*>(&data.iconId), sizeof(data.iconId));
            input.read(reinterpret_cast<char*>(&data.primaryColor), sizeof(data.primaryColor));
            input.read(reinterpret_cast<char*>(&data.secondaryColor), sizeof(data.secondaryColor));
            input.read(reinterpret_cast<char*>(&data.glowColor), sizeof(data.glowColor));
            input.read(reinterpret_cast<char*>(&glow), sizeof(glow));
            if (!input || mode > static_cast<std::uint8_t>(GhostMode::Swing)) {
                log::warn("Ignoring truncated ghost data for level {}", level->m_levelID.value());
                return {};
            }
            data.flipX = flipX != 0;
            data.flipY = flipY != 0;
            data.mode = static_cast<GhostMode>(mode);
            data.glow = glow != 0;
            frames.push_back(data);
        }
        totalFrames += frameCount;
        runs.push_back(std::move(frames));
    }
    return runs;
}

void saveGhostRuns(
    GJGameLevel* level,
    std::vector<std::vector<GhostFrame>> const& runs
) {
    std::ofstream output(getGhostFilePath(level), std::ios::binary | std::ios::trunc);
    if (!output) {
        log::warn("Could not save ghosts for level {}", level->m_levelID.value());
        return;
    }

    auto const magic = GHOST_FILE_MAGIC;
    auto const runCount = static_cast<std::uint32_t>(runs.size());
    output.write(reinterpret_cast<char const*>(&magic), sizeof(magic));
    output.write(reinterpret_cast<char const*>(&runCount), sizeof(runCount));

    for (auto const& run : runs) {
        auto const frameCount = static_cast<std::uint32_t>(run.size());
        output.write(reinterpret_cast<char const*>(&frameCount), sizeof(frameCount));
        for (auto const& frame : run) {
            auto const flipX = static_cast<std::uint8_t>(frame.flipX);
            auto const flipY = static_cast<std::uint8_t>(frame.flipY);
            auto const mode = static_cast<std::uint8_t>(frame.mode);
            auto const glow = static_cast<std::uint8_t>(frame.glow);
            output.write(reinterpret_cast<char const*>(&frame.x), sizeof(frame.x));
            output.write(reinterpret_cast<char const*>(&frame.y), sizeof(frame.y));
            output.write(reinterpret_cast<char const*>(&frame.rotation), sizeof(frame.rotation));
            output.write(reinterpret_cast<char const*>(&frame.scaleX), sizeof(frame.scaleX));
            output.write(reinterpret_cast<char const*>(&frame.scaleY), sizeof(frame.scaleY));
            output.write(reinterpret_cast<char const*>(&flipX), sizeof(flipX));
            output.write(reinterpret_cast<char const*>(&flipY), sizeof(flipY));
            output.write(reinterpret_cast<char const*>(&mode), sizeof(mode));
            output.write(reinterpret_cast<char const*>(&frame.iconId), sizeof(frame.iconId));
            output.write(reinterpret_cast<char const*>(&frame.primaryColor), sizeof(frame.primaryColor));
            output.write(reinterpret_cast<char const*>(&frame.secondaryColor), sizeof(frame.secondaryColor));
            output.write(reinterpret_cast<char const*>(&frame.glowColor), sizeof(frame.glowColor));
            output.write(reinterpret_cast<char const*>(&glow), sizeof(glow));
        }
    }

    if (!output) {
        log::warn("Failed while saving ghosts for level {}", level->m_levelID.value());
    }
}
}

class $modify(AttemptCounterPlayLayer, PlayLayer) {
    struct Fields {
        unsigned int attempt = 1;
        CCLabelBMFont* label = nullptr;
        std::vector<GhostFrame> currentRun;
        std::vector<std::vector<GhostFrame>> savedRuns;
        std::vector<SimplePlayer*> ghostSprites;
        std::vector<GhostAppearance> ghostAppearances;
        std::uint32_t frameIndex = 0;
    };

    void clearGhostSprites() {
        for (auto* sprite : m_fields->ghostSprites) {
            if (sprite) {
                sprite->removeFromParent();
            }
        }
        m_fields->ghostSprites.clear();
        m_fields->ghostAppearances.clear();
    }

    void spawnGhostSprites() {
        clearGhostSprites();
        if (!m_objectLayer) {
            return;
        }

        for (std::size_t i = 0; i < m_fields->savedRuns.size(); ++i) {
            auto* sprite = SimplePlayer::create(0);
            if (sprite) {
                sprite->setOpacity(90);
                sprite->setVisible(false);
                m_objectLayer->addChild(sprite, 999);
            }
            m_fields->ghostSprites.push_back(sprite);
            m_fields->ghostAppearances.push_back({});
        }
    }

    void saveCurrentRunAsGhost() {
        if (!m_level || m_fields->currentRun.empty()) {
            return;
        }

        m_fields->savedRuns.push_back(m_fields->currentRun);
        std::uint32_t totalFrames = 0;
        for (auto const& run : m_fields->savedRuns) {
            totalFrames += static_cast<std::uint32_t>(run.size());
        }

        while (m_fields->savedRuns.size() > MAX_GHOST_RUNS ||
            totalFrames > MAX_TOTAL_FRAMES) {
            totalFrames -= static_cast<std::uint32_t>(m_fields->savedRuns.front().size());
            m_fields->savedRuns.erase(m_fields->savedRuns.begin());
        }
        saveGhostRuns(m_level, m_fields->savedRuns);
    }

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        m_fields->attempt = 1;
        m_fields->label = CCLabelBMFont::create("Attempt 1", "bigFont.fnt");
        if (m_fields->label) {
            auto const winSize = CCDirector::sharedDirector()->getWinSize();
            m_fields->label->setAnchorPoint({0.f, 1.f});
            m_fields->label->setPosition({20.f, winSize.height - 20.f});
            m_fields->label->setScale(0.55f);
            m_fields->label->setZOrder(10000);
            this->addChild(m_fields->label);
        }

        if (m_level) {
            m_fields->savedRuns = loadGhostRuns(m_level);
            spawnGhostSprites();
        }

        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!m_level || !m_player1) {
            return;
        }

        if (m_fields->currentRun.size() < MAX_FRAMES_PER_RUN) {
            auto const position = m_player1->getPosition();
            auto* manager = GameManager::get();
            auto const mode = getGhostMode(m_player1);
            m_fields->currentRun.push_back({
                position.x,
                position.y,
                m_player1->getRotation(),
                m_player1->getScaleX(),
                m_player1->getScaleY(),
                m_player1->isFlipX(),
                m_player1->m_isUpsideDown,
                mode,
                static_cast<std::uint32_t>(getIconId(mode, manager)),
                static_cast<std::uint32_t>(manager->getPlayerColor()),
                static_cast<std::uint32_t>(manager->getPlayerColor2()),
                static_cast<std::uint32_t>(manager->getPlayerGlowColor()),
                manager->getPlayerGlow()
            });
        }

        auto const count = std::min(m_fields->savedRuns.size(), m_fields->ghostSprites.size());
        for (std::size_t i = 0; i < count; ++i) {
            auto* sprite = m_fields->ghostSprites[i];
            auto const& run = m_fields->savedRuns[i];
            if (!sprite || m_fields->frameIndex >= run.size()) {
                if (sprite) {
                    sprite->setVisible(false);
                }
                continue;
            }

            auto const& frame = run[m_fields->frameIndex];
            auto& appearance = m_fields->ghostAppearances[i];
            if (appearance.mode != frame.mode || appearance.iconId != frame.iconId ||
                appearance.primaryColor != frame.primaryColor ||
                appearance.secondaryColor != frame.secondaryColor ||
                appearance.glowColor != frame.glowColor || appearance.glow != frame.glow) {
                sprite->updatePlayerFrame(static_cast<int>(frame.iconId), getIconType(frame.mode));
                sprite->setColors(
                    GameManager::get()->colorForIdx(static_cast<int>(frame.primaryColor)),
                    GameManager::get()->colorForIdx(static_cast<int>(frame.secondaryColor))
                );
                if (frame.glow) {
                    sprite->tryEnableCustomGlowColor(static_cast<int>(frame.glowColor));
                } else {
                    sprite->disableCustomGlowColor();
                }
                sprite->setOpacity(90);
                appearance = {
                    frame.iconId,
                    frame.primaryColor,
                    frame.secondaryColor,
                    frame.glowColor,
                    frame.mode,
                    frame.glow
                };
            }
            sprite->setPosition({frame.x, frame.y});
            sprite->setRotation(frame.rotation);
            sprite->setScaleX(frame.scaleX);
            sprite->setScaleY(frame.scaleY);
            sprite->setFlipX(frame.flipX);
            sprite->setFlipY(frame.flipY);
            sprite->setVisible(true);
        }
        ++m_fields->frameIndex;
    }

    void resetLevel() {
        saveCurrentRunAsGhost();
        clearGhostSprites();
        PlayLayer::resetLevel();
        ++m_fields->attempt;
        m_fields->currentRun.clear();
        m_fields->frameIndex = 0;

        if (m_fields->label) {
            auto const text = "Attempt " + std::to_string(m_fields->attempt);
            m_fields->label->setString(text.c_str());
        }

        if (m_level) {
            spawnGhostSprites();
        }
    }
};
