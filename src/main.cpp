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

        log::info("IA-Deco loaded. Initial prototype menu is ready.");
        return true;
    }

    void onIADecoButton(CCObject*) {
        iadeco::Options options;
        options.style = iadeco::Style::GriefInspired;

        auto description = iadeco::makePreviewDescription(options);
        FLAlertLayer::create(
            "IA-Deco | Prototype",
            description,
            "OK"
        )->show();
    }
};
