#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include "DecorationEngine.hpp"

using namespace geode::prelude;

class $modify(IADecoMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto menu = this->getChildByID("bottom-menu");
        if (!menu) {
            log::warn("IA-Deco: bottom-menu was not found.");
            return true;
        }

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_likeBtn_001.png");
        if (!sprite) {
            log::warn("IA-Deco: could not load the menu button sprite.");
            return true;
        }

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(IADecoMenuLayer::onIADecoButton)
        );
        button->setID("ia-deco-open-button"_spr);
        menu->addChild(button);
        menu->updateLayout();

        log::info("IA-Deco prototype menu button added.");
        return true;
    }

    void onIADecoButton(CCObject*) {
        auto mod = Mod::get();

        const auto styleName = mod->getSettingValue<std::string>("style");
        iadeco::Options options;
        options.style = styleName == "TIDAL WAVE-inspired"
            ? iadeco::Style::TidalWaveInspired
            : iadeco::Style::GriefInspired;
        options.density = static_cast<float>(mod->getSettingValue<double>("density"));
        options.effects = static_cast<float>(mod->getSettingValue<double>("effects"));
        options.complexity = static_cast<float>(mod->getSettingValue<double>("complexity"));

        FLAlertLayer::create(
            "IA-Deco | Preview prototype",
            iadeco::makePreviewDescription(options),
            "OK"
        )->show();
    }
};
