#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

#include <string>

using namespace geode::prelude;

// First editor integration: expose IA-Deco inside the actual Geometry Dash editor
// and inspect the current layout without modifying it.
class $modify(IADecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) {
            return false;
        }

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_likeBtn_001.png");
        if (!sprite) {
            log::warn("IA-Deco: editor button sprite could not be loaded.");
            return true;
        }

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(IADecoEditorUI::onIADecoEditorButton)
        );
        button->setID("ia-deco-editor-button"_spr);

        auto menu = CCMenu::create();
        if (!menu) {
            return true;
        }

        menu->addChild(button);
        const auto winSize = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({ winSize.width - 36.f, 104.f });
        this->addChild(menu, 1000);

        log::info("IA-Deco: editor integration loaded.");
        return true;
    }

    void onIADecoEditorButton(CCObject*) {
        auto editor = LevelEditorLayer::get();
        auto objects = editor ? editor->getAllObjects() : nullptr;
        const auto objectCount = objects ? objects->count() : 0;

        const auto style = Mod::get()->getSettingValue<std::string>("style");
        const auto density = Mod::get()->getSettingValue<double>("density");
        const auto effects = Mod::get()->getSettingValue<double>("effects");
        const auto complexity = Mod::get()->getSettingValue<double>("complexity");

        std::string message =
            "EDITOR LAYOUT DETECTED\n"
            "Objects found: " + std::to_string(objectCount) + "\n\n" +
            "Selected preset: " + style + "\n" +
            "Density: " + std::to_string(static_cast<int>(density * 100.0)) + "%\n" +
            "Effects: " + std::to_string(static_cast<int>(effects * 100.0)) + "%\n" +
            "Complexity: " + std::to_string(static_cast<int>(complexity * 100.0)) + "%\n\n" +
            "The editor connection is active. This first stage only reads the layout; "
            "it does not add, move, or delete objects. Visual preview and decoration "
            "generation are still under development.";

        FLAlertLayer::create("IA-Deco | Editor", message, "OK")->show();
    }
};
