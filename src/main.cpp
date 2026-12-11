#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <string>

using namespace geode::prelude;

class $modify(AttemptCounterPlayLayer, PlayLayer) {
    struct Fields {
        unsigned int attempt = 1;
        CCLabelBMFont* label = nullptr;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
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

        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        ++m_fields->attempt;

        if (m_fields->label) {
            auto const text = "Attempt " + std::to_string(m_fields->attempt);
            m_fields->label->setString(text.c_str());
        }
    }
};
