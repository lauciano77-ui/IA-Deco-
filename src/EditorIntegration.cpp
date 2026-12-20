#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

#include <algorithm>
#include <limits>
#include <string>

using namespace geode::prelude;

// IA-Deco editor entry point. This analysis is read-only: it never changes
// or deletes the player's existing level objects.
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

        float left = std::numeric_limits<float>::max();
        float right = std::numeric_limits<float>::lowest();
        float bottom = std::numeric_limits<float>::max();
        float top = std::numeric_limits<float>::lowest();

        if (objects) {
            for (unsigned int i = 0; i < objects->count(); ++i) {
                auto object = static_cast<GameObject*>(objects->objectAtIndex(i));
                if (!object) continue;

                const auto rect = object->getObjectRect();
                left = std::min(left, rect.origin.x);
                right = std::max(right, rect.origin.x + rect.size.width);
                bottom = std::min(bottom, rect.origin.y);
                top = std::max(top, rect.origin.y + rect.size.height);
            }
        }

        const auto style = Mod::get()->getSettingValue<std::string>("style");
        const auto density = Mod::get()->getSettingValue<double>("density");
        const auto effects = Mod::get()->getSettingValue<double>("effects");
        const auto complexity = Mod::get()->getSettingValue<double>("complexity");

        std::string bounds = "Layout bounds: not available";
        if (objectCount > 0) {
            bounds =
                "Layout width: " + std::to_string(static_cast<int>(right - left)) + " units\n" +
                "Layout height: " + std::to_string(static_cast<int>(top - bottom)) + " units";
        }

        std::string message =
            "EDITOR LAYOUT ANALYSIS\n"
            "Objects detected: " + std::to_string(objectCount) + "\n" +
            bounds + "\n\n" +
            "Preset: " + style + "\n" +
            "Density: " + std::to_string(static_cast<int>(density * 100.0)) + "%\n" +
            "Effects: " + std::to_string(static_cast<int>(effects * 100.0)) + "%\n" +
            "Complexity: " + std::to_string(static_cast<int>(complexity * 100.0)) + "%\n\n" +
            "Read-only analysis: your layout has not been modified. "
            "Visual preview and decoration generation are still in development.";

        FLAlertLayer::create("IA-Deco | Layout", message, "OK")->show();
    }
};
