#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

#include "DecorationEngine.hpp"

#include <algorithm>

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

        const auto ozzyPath = (Mod::get()->getResourcesDir() / "ozzy.jpg").string();
        auto sprite = CCSprite::create(ozzyPath.c_str());
        if (!sprite) {
            log::warn("IA-Deco: Ozzy menu portrait could not be loaded; using the fallback icon.");
            sprite = CCSprite::createWithSpriteFrameName("GJ_likeBtn_001.png");
        }
        if (!sprite) {
            log::warn("IA-Deco: neither Ozzy portrait nor fallback menu icon could be loaded.");
            return true;
        }
        const auto portraitSize = sprite->getContentSize();
        sprite->setScale(32.f / std::max(1.f, std::max(portraitSize.width, portraitSize.height)));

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
