#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

using namespace geode::prelude;

// Keep generated objects grouped into one native editor undo step. This helper
// is intentionally not called until the generator has a verified object plan.
namespace {
    void registerGeneratedObjectsUndo(
        LevelEditorLayer* editor,
        cocos2d::CCArray* generatedObjects
    ) {
        if (!editor || !generatedObjects || generatedObjects->count() == 0) {
            return;
        }

        auto undo = UndoObject::createWithArray(
            generatedObjects,
            UndoCommand::New
        );
        if (!undo) {
            log::warn("IA-Deco: could not create an undo record for generated objects.");
            return;
        }

        editor->addToUndoList(undo, false);
    }
}

// IA-Deco editor entry point. The preview is read-only: it never changes,
// moves, or deletes the player's original level objects.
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
        // Pressing the button again closes the mini-map.
        if (auto existing = this->getChildByID("ia-deco-preview-panel"_spr)) {
            this->removeChild(existing, true);
            return;
        }

        auto editor = LevelEditorLayer::get();
        auto objects = editor ? editor->getAllObjects() : nullptr;
        const auto objectCount = objects ? objects->count() : 0;

        float left = std::numeric_limits<float>::max();
        float right = std::numeric_limits<float>::lowest();
        float bottom = std::numeric_limits<float>::max();
        float top = std::numeric_limits<float>::lowest();

        if (objects) {
            for (unsigned int i = 0; i < objectCount; ++i) {
                auto object = static_cast<GameObject*>(objects->objectAtIndex(i));
                if (!object) continue;

                const auto rect = object->getObjectRect();
                left = std::min(left, rect.origin.x);
                right = std::max(right, rect.origin.x + rect.size.width);
                bottom = std::min(bottom, rect.origin.y);
                top = std::max(top, rect.origin.y + rect.size.height);
            }
        }

        auto panel = CCLayerColor::create(ccc4(8, 13, 27, 235), 260.f, 112.f);
        if (!panel) {
            FLAlertLayer::create("IA-Deco", "Could not create the layout preview panel.", "OK")->show();
            return;
        }

        panel->setID("ia-deco-preview-panel"_spr);
        panel->setAnchorPoint({ 0.f, 0.f });
        const auto winSize = CCDirector::sharedDirector()->getWinSize();
        panel->setPosition({ 16.f, winSize.height - 128.f });

        const auto style = Mod::get()->getSettingValue<std::string>("style");
        const float density = std::clamp(static_cast<float>(
            Mod::get()->getSettingValue<double>("density")
        ), 0.f, 1.f);
        const float effects = std::clamp(static_cast<float>(
            Mod::get()->getSettingValue<double>("effects")
        ), 0.f, 1.f);
        const float complexity = std::clamp(static_cast<float>(
            Mod::get()->getSettingValue<double>("complexity")
        ), 0.f, 1.f);
        const ccColor4F objectColor = style == "TIDAL WAVE-inspired"
            ? ccColor4F{ 0.20f, 0.82f, 1.00f, 0.95f }
            : ccColor4F{ 1.00f, 0.36f, 0.62f, 0.95f };
        const ccColor4F suggestionColor = style == "TIDAL WAVE-inspired"
            ? ccColor4F{ 0.45f, 1.00f, 0.82f, 0.95f }
            : ccColor4F{ 1.00f, 0.78f, 0.30f, 0.95f };

        auto drawing = CCDrawNode::create();
        unsigned int suggestedCount = 0;
        if (drawing) {
            panel->addChild(drawing, 1);

            const float layoutWidth = std::max(1.f, right - left);
            const float layoutHeight = std::max(1.f, top - bottom);
            const unsigned int stride = std::max(1u, (objectCount + 1199u) / 1200u);
            std::vector<CCPoint> mappedObjects;
            mappedObjects.reserve(std::min(objectCount, 1200u));

            if (objects && objectCount > 0) {
                for (unsigned int i = 0; i < objectCount; i += stride) {
                    auto object = static_cast<GameObject*>(objects->objectAtIndex(i));
                    if (!object) continue;

                    const auto rect = object->getObjectRect();
                    const float centerX = rect.origin.x + rect.size.width * 0.5f;
                    const float centerY = rect.origin.y + rect.size.height * 0.5f;
                    const CCPoint point{
                        10.f + ((centerX - left) / layoutWidth) * 240.f,
                        10.f + ((centerY - bottom) / layoutHeight) * 92.f
                    };
                    mappedObjects.push_back(point);
                    drawing->drawDot(point, 1.7f, objectColor);
                }
            }

            // First decoration-planning pass: find open cells in the schematic.
            // These markers are suggestions only; no game objects are inserted.
            const float minimumDistance = 16.f - density * 9.f;
            const int gridRows = 3 + static_cast<int>(complexity * 3.f);
            const int gridColumns = 8 + static_cast<int>(complexity * 6.f);
            const float horizontalStep = 224.f / static_cast<float>(gridColumns - 1);
            const float verticalStep = 76.f / static_cast<float>(gridRows - 1);
            const float accentWidth = 0.55f + effects * 0.95f;
            for (int row = 0; row < gridRows; ++row) {
                for (int column = 0; column < gridColumns; ++column) {
                    const CCPoint candidate{
                        18.f + static_cast<float>(column) * horizontalStep,
                        18.f + static_cast<float>(row) * verticalStep
                    };

                    float nearest = std::numeric_limits<float>::max();
                    for (const auto& point : mappedObjects) {
                        const float dx = point.x - candidate.x;
                        const float dy = point.y - candidate.y;
                        nearest = std::min(nearest, std::sqrt(dx * dx + dy * dy));
                    }

                    if (!mappedObjects.empty() && nearest < minimumDistance) {
                        continue;
                    }

                    // Small plus-shaped marks distinguish proposed accents
                    // from the round dots representing existing layout objects.
                    drawing->drawSegment(
                        { candidate.x - 2.4f, candidate.y },
                        { candidate.x + 2.4f, candidate.y },
                        accentWidth,
                        suggestionColor
                    );
                    drawing->drawSegment(
                        { candidate.x, candidate.y - 2.4f },
                        { candidate.x, candidate.y + 2.4f },
                        0.8f,
                        suggestionColor
                    );
                    ++suggestedCount;
                }
            }
        }

        this->addChild(panel, 1001);

        std::string message =
            "READ-ONLY DECORATION PLAN\n\n"
            "Objects detected: " + std::to_string(objectCount) + "\n" +
            "Open-space markers: " + std::to_string(suggestedCount) + "\n" +
            "Preset: " + style + "\n\n" +
            "Round dots show your layout. Small crosses show possible decoration areas. "
            "Density controls spacing, complexity controls planning detail, and effects controls accent strength. "
            "This is a planning preview only: GENERAR is not connected yet, "
            "and your level has not been modified.";

        FLAlertLayer::create("IA-Deco | Style preview", message, "OK")->show();
    }
};
