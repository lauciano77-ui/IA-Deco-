#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

#include "DecorationEngine.hpp"
#include "AIPlanner.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

using namespace geode::prelude;

// A small floating menu that can be dragged around the editor screen.
class DraggableIADecoMenu : public CCMenu {
public:
    static DraggableIADecoMenu* create() {
        auto ret = new DraggableIADecoMenu();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (!CCMenu::ccTouchBegan(touch, event)) return false;
        if (auto parent = this->getParent()) {
            m_lastTouch = parent->convertToNodeSpace(touch->getLocation());
        }
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        CCMenu::ccTouchMoved(touch, event);
        auto parent = this->getParent();
        if (!parent) return;
        const auto current = parent->convertToNodeSpace(touch->getLocation());
        const auto delta = current - m_lastTouch;
        auto position = this->getPosition();
        position += delta;
        const auto size = CCDirector::sharedDirector()->getWinSize();
        position.x = std::clamp(position.x, 18.f, size.width - 18.f);
        position.y = std::clamp(position.y, 18.f, size.height - 18.f);
        this->setPosition(position);
        m_lastTouch = current;
    }

private:
    CCPoint m_lastTouch = CCPointZero;
};

// IA-Deco editor panel: a custom, mobile-friendly layout inspired by the
// workflow of auto-decoration tools. The preview remains read-only.
class $modify(IADecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) {
            return false;
        }

        // Use the user's Ozzy portrait as the editor shortcut instead of
        // Geometry Dash's generic thumbs-up sprite.
        const auto ozzyPath = (Mod::get()->getResourcesDir() / "ozzy.jpg").string();
        auto sprite = CCSprite::create(ozzyPath.c_str());
        if (!sprite) {
            log::warn("IA-Deco: Ozzy portrait could not be loaded; using the fallback icon.");
            sprite = CCSprite::createWithSpriteFrameName("GJ_likeBtn_001.png");
        }
        if (!sprite) {
            log::warn("IA-Deco: neither Ozzy portrait nor fallback icon could be loaded.");
            return true;
        }

        const auto ozzySize = sprite->getContentSize();
        const float ozzyScale = 36.f / std::max(
            1.f, std::max(ozzySize.width, ozzySize.height)
        );
        sprite->setScale(ozzyScale);
        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(IADecoEditorUI::onIADecoEditorButton)
        );
        button->setID("ia-deco-editor-button"_spr);

        auto menu = DraggableIADecoMenu::create();
        if (!menu) return true;

        menu->addChild(button);
        const auto winSize = CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({ winSize.width - 36.f, 104.f });
        this->addChild(menu, 1000);

        log::info("IA-Deco: editor integration loaded.");
        return true;
    }

    void onIADecoEditorButton(CCObject*) {
        if (auto existing = this->getChildByID("ia-deco-preview-panel"_spr)) {
            this->removeChild(existing, true);
            return;
        }

        auto editor = LevelEditorLayer::get();
        auto objects = editor ? editor->getAllObjects() : nullptr;
        const unsigned int objectCount = objects ? objects->count() : 0;
        constexpr unsigned int kMaxLayoutObjects = 15000;
        const bool exceedsObjectLimit = objectCount > kMaxLayoutObjects;
        const unsigned int processedObjectCount = std::min(objectCount, kMaxLayoutObjects);

        float left = std::numeric_limits<float>::max();
        float right = std::numeric_limits<float>::lowest();
        float bottom = std::numeric_limits<float>::max();
        float top = std::numeric_limits<float>::lowest();
        unsigned int validObjectCount = 0;

        if (objects) {
            for (unsigned int i = 0; i < processedObjectCount; ++i) {
                auto object = static_cast<GameObject*>(objects->objectAtIndex(i));
                if (!object) continue;
                const auto rect = object->getObjectRect();
                if (!std::isfinite(rect.origin.x) || !std::isfinite(rect.origin.y) ||
                    !std::isfinite(rect.size.width) || !std::isfinite(rect.size.height) ||
                    rect.size.width <= 0.f || rect.size.height <= 0.f) continue;
                ++validObjectCount;
                left = std::min(left, rect.origin.x);
                right = std::max(right, rect.origin.x + rect.size.width);
                bottom = std::min(bottom, rect.origin.y);
                top = std::max(top, rect.origin.y + rect.size.height);
            }
        }

        const auto winSize = CCDirector::sharedDirector()->getWinSize();
        const float panelWidth = std::max(300.f, std::min(430.f, winSize.width - 24.f));
        const float panelHeight = std::max(285.f, std::min(348.f, winSize.height - 24.f));
        auto panel = CCLayerColor::create(ccc4(7, 11, 22, 252), panelWidth, panelHeight);
        if (!panel) {
            FLAlertLayer::create("IA-Deco", "Could not create the decoration panel.", "OK")->show();
            return;
        }

        panel->setID("ia-deco-preview-panel"_spr);
        panel->setAnchorPoint({ 0.f, 0.f });
        panel->setPosition({ 12.f, (winSize.height - panelHeight) * 0.5f });

        const bool hasUsableLayout = !exceedsObjectLimit && validObjectCount > 0 &&
            std::isfinite(left) && std::isfinite(right) &&
            std::isfinite(bottom) && std::isfinite(top) &&
            (right - left) >= 70.f && (top - bottom) >= 35.f;

        const auto style = Mod::get()->getSettingValue<std::string>("style");
        const bool tidal = style == "TIDAL WAVE-inspired";
        panel->setColor(tidal ? ccc3(6, 19, 32) : ccc3(23, 7, 15));
        auto topBar = CCLayerColor::create(ccc4(16, 25, 43, 255), panelWidth - 2.f, 42.f);
        if (topBar) { topBar->setPosition({ 1.f, panelHeight - 43.f }); panel->addChild(topBar, 1); }
        const ccColor3B accent = tidal ? ccc3(35, 225, 255) : ccc3(190, 20, 38);
        auto accentLine = CCLayerColor::create(ccc4(accent.r, accent.g, accent.b, 255), panelWidth - 28.f, 2.f);
        if (accentLine) { accentLine->setPosition({ 14.f, panelHeight - 45.f }); panel->addChild(accentLine, 2); }
        iadeco::Options options;
        options.style = tidal ? iadeco::Style::TidalWaveInspired : iadeco::Style::GriefInspired;
        options.density = std::clamp(static_cast<float>(Mod::get()->getSettingValue<double>("density")), 0.f, 1.f);
        options.effects = std::clamp(static_cast<float>(Mod::get()->getSettingValue<double>("effects")), 0.f, 1.f);
        options.complexity = std::clamp(static_cast<float>(Mod::get()->getSettingValue<double>("complexity")), 0.f, 1.f);
        // Tidal Wave needs a stronger layered baseline than the neutral preset.
        // Keep the user's settings as minimums, then let Ozi tune the layout.
        if (tidal) {
            options.density = std::max(options.density, 0.72f);
            options.effects = std::max(options.effects, 0.78f);
            options.complexity = std::max(options.complexity, 0.72f);
        }
        const bool assistantEnabled = Mod::get()->getSettingValue<bool>("intelligent-assistant");

        const ccColor4F objectColor = tidal
            ? ccColor4F{ 0.22f, 0.90f, 1.00f, 1.00f }
            : ccColor4F{ 0.92f, 0.04f, 0.10f, 1.00f };
        const ccColor4F suggestionColor = tidal
            ? ccColor4F{ 0.30f, 1.00f, 0.72f, 1.00f }
            : ccColor4F{ 0.72f, 0.015f, 0.045f, 1.00f };
        const ccColor4F glowColor = tidal
            ? ccColor4F{ 0.08f, 0.62f, 1.00f, 0.20f }
            : ccColor4F{ 0.85f, 0.015f, 0.035f, 0.22f };
        const ccColor4F flashColor = tidal
            ? ccColor4F{ 0.72f, 1.00f, 1.00f, 0.85f }
            : ccColor4F{ 1.00f, 0.28f, 0.22f, 0.88f };

        // Ozzy is the visible face of the local IA assistant, not only the editor shortcut.
        const auto ozzyAvatarPath = (Mod::get()->getResourcesDir() / "ozzy.jpg").string();
        auto ozzyAvatar = CCSprite::create(ozzyAvatarPath.c_str());
        if (ozzyAvatar) {
            const auto avatarSize = ozzyAvatar->getContentSize();
            const float avatarScale = 30.f / std::max(1.f, std::max(avatarSize.width, avatarSize.height));
            ozzyAvatar->setScale(avatarScale);
            ozzyAvatar->setPosition({ panelWidth - 27.f, panelHeight - 22.f });
            panel->addChild(ozzyAvatar, 8);
        } else {
            log::warn("IA-Deco: Ozzy assistant avatar could not be loaded.");
        }

        // Header and section labels.
        auto title = CCLabelBMFont::create("IA-DECO", "bigFont.fnt");
        if (title) {
            title->setAnchorPoint({ 0.f, 0.5f });
            title->setPosition({ 14.f, panelHeight - 22.f });
            title->setScale(0.62f);
            title->setColor(accent);
            panel->addChild(title, 5);
        }

        auto subtitle = CCLabelBMFont::create("AUTO DECO STUDIO", "goldFont.fnt");
        if (subtitle) {
            subtitle->setAnchorPoint({ 0.f, 0.5f });
            subtitle->setPosition({ 112.f, panelHeight - 22.f });
            subtitle->setScale(0.34f);
            subtitle->setColor(ccc3(190, 205, 225));
            panel->addChild(subtitle, 5);
        }

        auto buildTag = CCLabelBMFont::create("BETA 0.X  //  GD 2.2091", "goldFont.fnt");
        if (buildTag) {
            buildTag->setAnchorPoint({ 1.f, 0.5f });
            buildTag->setPosition({ panelWidth - 49.f, panelHeight - 22.f });
            buildTag->setScale(0.25f);
            buildTag->setColor(ccc3(125, 155, 185));
            panel->addChild(buildTag, 5);
        }

        auto styleLabel = CCLabelBMFont::create("CHOOSE YOUR STYLE", "goldFont.fnt");
        if (styleLabel) {
            styleLabel->setAnchorPoint({ 0.f, 0.5f });
            styleLabel->setPosition({ 15.f, panelHeight - 61.f });
            styleLabel->setScale(0.42f);
            styleLabel->setColor(ccc3(220, 230, 245));
            panel->addChild(styleLabel, 5);
        }

        // Two selectable style cards.
        auto styleMenu = CCMenu::create();
        styleMenu->setPosition({ 0.f, 0.f });
        auto griefLabel = CCLabelBMFont::create(
            tidal ? "GRIEF" : "[ GRIEF ]", "bigFont.fnt"
        );
        auto tidalLabel = CCLabelBMFont::create(
            tidal ? "[ TIDAL WAVE ]" : "TIDAL WAVE", "bigFont.fnt"
        );
        if (griefLabel && tidalLabel) {
            griefLabel->setScale(0.42f);
            tidalLabel->setScale(0.42f);
            griefLabel->setColor(tidal ? ccc3(175, 185, 205) : ccc3(255, 55, 75));
            tidalLabel->setColor(tidal ? ccc3(55, 235, 255) : ccc3(175, 185, 205));
            auto griefButton = CCMenuItemLabel::create(
                griefLabel, this, menu_selector(IADecoEditorUI::onIADecoGrief)
            );
            auto tidalButton = CCMenuItemLabel::create(
                tidalLabel, this, menu_selector(IADecoEditorUI::onIADecoTidal)
            );
            griefButton->setPosition({ panelWidth * 0.27f, panelHeight - 75.f });
            tidalButton->setPosition({ panelWidth * 0.73f, panelHeight - 75.f });
            styleMenu->addChild(griefButton);
            styleMenu->addChild(tidalButton);
        }
        panel->addChild(styleMenu, 10);

        // Load the user's actual reference artwork from the mod resources.
        // Images are intentionally displayed as thumbnails, not approximated
        // with placeholder lines or symbols.
        const auto griefThumbPath = (Mod::get()->getResourcesDir() / "grief.jpg").string();
        const auto tidalThumbPath = (Mod::get()->getResourcesDir() / "tidal-wave.jpg").string();
        auto griefThumb = CCSprite::create(griefThumbPath.c_str());
        auto tidalThumb = CCSprite::create(tidalThumbPath.c_str());
        // Card backplates keep the two reference images visually separated.
        auto griefCard = CCLayerColor::create(
            ccc4(25, 15, 29, 255), panelWidth * 0.43f, 56.f
        );
        auto tidalCard = CCLayerColor::create(
            ccc4(8, 29, 43, 255), panelWidth * 0.43f, 56.f
        );
        if (griefCard) {
            griefCard->setPosition({ panelWidth * 0.055f, panelHeight - 143.f });
            panel->addChild(griefCard, 6);
            auto edge = CCLayerColor::create(ccc4(205, 28, 52, 255), 3.f, 56.f);
            if (edge) { edge->setPosition({ panelWidth * 0.055f, panelHeight - 143.f }); panel->addChild(edge, 7); }
        }
        if (tidalCard) {
            tidalCard->setPosition({ panelWidth * 0.515f, panelHeight - 143.f });
            panel->addChild(tidalCard, 6);
            auto edge = CCLayerColor::create(ccc4(35, 220, 255, 255), 3.f, 56.f);
            if (edge) { edge->setPosition({ panelWidth * 0.515f, panelHeight - 143.f }); panel->addChild(edge, 7); }
        }

        if (griefThumb) {
            const auto size = griefThumb->getContentSize();
            const float fitScale = std::min(
                (panelWidth * 0.41f) / std::max(1.f, size.width),
                43.f / std::max(1.f, size.height)
            );
            griefThumb->setPosition({ panelWidth * 0.27f, panelHeight - 115.f });
            griefThumb->setScale(fitScale);
            panel->addChild(griefThumb, 8);
        } else {
            log::warn("IA-Deco: GRIEF reference thumbnail could not be loaded; showing safe fallback.");
            auto fallback = CCLayerColor::create(ccc4(105, 8, 25, 255), panelWidth * 0.40f, 42.f);
            if (fallback) {
                fallback->setPosition({ panelWidth * 0.27f, panelHeight - 136.f });
                panel->addChild(fallback, 8);
                auto fallbackLabel = CCLabelBMFont::create("GRIEF STYLE", "goldFont.fnt");
                if (fallbackLabel) {
                    fallbackLabel->setPosition({ panelWidth * 0.27f, panelHeight - 115.f });
                    fallbackLabel->setScale(0.42f);
                    fallbackLabel->setColor(ccc3(255, 115, 125));
                    panel->addChild(fallbackLabel, 9);
                }
            }
        }

        if (tidalThumb) {
            const auto size = tidalThumb->getContentSize();
            const float fitScale = std::min(
                (panelWidth * 0.41f) / std::max(1.f, size.width),
                43.f / std::max(1.f, size.height)
            );
            tidalThumb->setPosition({ panelWidth * 0.73f, panelHeight - 115.f });
            tidalThumb->setScale(fitScale);
            panel->addChild(tidalThumb, 8);
        } else {
            log::warn("IA-Deco: TIDAL WAVE reference thumbnail could not be loaded; showing safe fallback.");
            auto fallback = CCLayerColor::create(ccc4(5, 105, 145, 255), panelWidth * 0.40f, 42.f);
            if (fallback) {
                fallback->setPosition({ panelWidth * 0.73f, panelHeight - 136.f });
                panel->addChild(fallback, 8);
                auto fallbackLabel = CCLabelBMFont::create("TIDAL WAVE", "goldFont.fnt");
                if (fallbackLabel) {
                    fallbackLabel->setPosition({ panelWidth * 0.73f, panelHeight - 115.f });
                    fallbackLabel->setScale(0.42f);
                    fallbackLabel->setColor(ccc3(170, 250, 255));
                    panel->addChild(fallbackLabel, 9);
                }
            }
        }

        // Framed miniature preview area, separated from the preset cards.
        const float previewY = 82.f;
        const float previewHeight = panelHeight - 238.f;
        auto previewFrame = CCLayerColor::create(
            ccc4(3, 7, 17, 255), panelWidth - 28.f, previewHeight
        );
        if (previewFrame) {
            previewFrame->setPosition({ 14.f, previewY });
            panel->addChild(previewFrame, 1);
        }

        auto previewCaption = CCLabelBMFont::create(
            tidal ? "OCEAN FLOW // LIVE PREVIEW" : "CRIMSON CORE // LIVE PREVIEW",
            "goldFont.fnt"
        );
        if (previewCaption) {
            previewCaption->setAnchorPoint({ 0.f, 0.5f });
            previewCaption->setPosition({ 16.f, previewY + previewHeight - 9.f });
            previewCaption->setScale(0.30f);
            previewCaption->setColor(tidal ? ccc3(85, 225, 255) : ccc3(255, 95, 110));
            panel->addChild(previewCaption, 4);
        }

        auto drawing = CCDrawNode::create();
        unsigned int suggestedCount = 0;
        if (drawing) {
            drawing->setPosition({ 14.f, previewY });
            panel->addChild(drawing, 2);

            const float mapWidth = panelWidth - 48.f;
            const float mapHeight = std::max(24.f, previewHeight - 18.f);
            const float layoutWidth = hasUsableLayout ? std::max(1.f, right - left) : 1.f;
            const float layoutHeight = hasUsableLayout ? std::max(1.f, top - bottom) : 1.f;
            options.layoutWidth = layoutWidth;
            options.layoutHeight = layoutHeight;
            const float scaleX = mapWidth / 224.f;
            const float scaleY = mapHeight / 76.f;
            const unsigned int sampleStride = std::max(1u, (validObjectCount + 1199u) / 1200u);
            std::vector<iadeco::PreviewPoint> mappedObjects;
            mappedObjects.reserve(std::min(validObjectCount, 1200u));

            if (objects && objectCount > 0 && hasUsableLayout) {
                unsigned int validOrdinal = 0;
                for (unsigned int i = 0; i < processedObjectCount; ++i) {
                    auto object = static_cast<GameObject*>(objects->objectAtIndex(i));
                    if (!object) continue;
                    const auto rect = object->getObjectRect();
                    if (!std::isfinite(rect.origin.x) || !std::isfinite(rect.origin.y) ||
                        !std::isfinite(rect.size.width) || !std::isfinite(rect.size.height) ||
                        rect.size.width <= 0.f || rect.size.height <= 0.f) continue;
                    const bool sample = (validOrdinal++ % sampleStride) == 0;
                    if (!sample) continue;
                    const float centerX = rect.origin.x + rect.size.width * 0.5f;
                    const float centerY = rect.origin.y + rect.size.height * 0.5f;
                    const float footprint = std::max(
                        rect.size.width / layoutWidth * 204.f,
                        rect.size.height / layoutHeight * 64.f
                    ) * 0.5f;
                    const iadeco::PreviewPoint point{
                        10.f + ((centerX - left) / layoutWidth) * 204.f,
                        6.f + ((centerY - bottom) / layoutHeight) * 64.f,
                        std::clamp(footprint, 0.f, 14.f)
                    };
                    mappedObjects.push_back(point);

                    // Render the original layout as readable block silhouettes.
                    // A dark outer stroke preserves contrast; the colored inner
                    // stroke and cross-highlight make the structure visible at
                    // the small mobile preview scale instead of looking like dots.
                    const float x1 = 4.f + ((rect.origin.x - left) / layoutWidth) * 204.f * scaleX;
                    const float x2 = 4.f + ((rect.origin.x + rect.size.width - left) / layoutWidth) * 204.f * scaleX;
                    const float y1 = 5.f + ((rect.origin.y - bottom) / layoutHeight) * 64.f * scaleY;
                    const float y2 = 5.f + ((rect.origin.y + rect.size.height - bottom) / layoutHeight) * 64.f * scaleY;
                    const ccColor4F blockShadow{ 0.005f, 0.012f, 0.025f, 0.98f };
                    const ccColor4F blockEdge = tidal
                        ? ccColor4F{ 0.12f, 0.42f, 0.62f, 0.98f }
                        : ccColor4F{ 0.42f, 0.035f, 0.075f, 0.98f };
                    const float edgeWidth = std::clamp(
                        std::min(x2 - x1, y2 - y1) * 0.18f, 1.0f, 2.6f
                    );
                    // Shadow and colored edge on all four sides.
                    drawing->drawSegment({ x1, y1 }, { x2, y1 }, edgeWidth + 1.8f, blockShadow);
                    drawing->drawSegment({ x2, y1 }, { x2, y2 }, edgeWidth + 1.8f, blockShadow);
                    drawing->drawSegment({ x2, y2 }, { x1, y2 }, edgeWidth + 1.8f, blockShadow);
                    drawing->drawSegment({ x1, y2 }, { x1, y1 }, edgeWidth + 1.8f, blockShadow);
                    drawing->drawSegment({ x1, y1 }, { x2, y1 }, edgeWidth, blockEdge);
                    drawing->drawSegment({ x2, y1 }, { x2, y2 }, edgeWidth, blockEdge);
                    drawing->drawSegment({ x2, y2 }, { x1, y2 }, edgeWidth, blockEdge);
                    drawing->drawSegment({ x1, y2 }, { x1, y1 }, edgeWidth, blockEdge);
                    // A restrained diagonal highlight gives each block a face.
                    if ((x2 - x1) > 2.0f && (y2 - y1) > 2.0f) {
                        drawing->drawSegment(
                            { x1 + 0.8f, y1 + 0.8f },
                            { x2 - 0.8f, y2 - 0.8f },
                            0.65f, objectColor
                        );
                    }
                }
            }

            const auto analysis = iadeco::analyzeLayout(mappedObjects);
            if (assistantEnabled) iadeco::applyIntelligentTuning(options, analysis);
            const auto suggestions = hasUsableLayout
                ? iadeco::buildDecorationPlan(mappedObjects, options)
                : std::vector<iadeco::PreviewPoint>{};

            if (!hasUsableLayout) {
                auto emptyLabel = CCLabelBMFont::create(
                    "ADD A LAYOUT TO START", "goldFont.fnt"
                );
                if (emptyLabel) {
                    emptyLabel->setPosition({ mapWidth * 0.5f + 4.f, mapHeight * 0.5f + 5.f });
                    emptyLabel->setScale(0.42f);
                    emptyLabel->setColor(ccc3(180, 195, 215));
                    drawing->addChild(emptyLabel);
                }
            }
            const auto marks = iadeco::buildPreviewMarks(suggestions, options);
            const float accentWidth = 0.65f + options.effects * 1.0f;
            size_t markIndex = 0;
            for (const auto& mark : marks) {
                const CCPoint point{ mark.position.x * scaleX + 4.f, mark.position.y * scaleY + 5.f };
                const ccColor4F coreColor = tidal
                    ? (markIndex % 4 == 0 ? ccColor4F{0.15f, 0.92f, 1.00f, 1.00f}
                      : markIndex % 4 == 1 ? ccColor4F{0.12f, 0.48f, 1.00f, 1.00f}
                      : markIndex % 4 == 2 ? ccColor4F{0.52f, 0.32f, 1.00f, 1.00f}
                      : ccColor4F{0.20f, 1.00f, 0.68f, 1.00f})
                    : (markIndex % 4 == 0 ? ccColor4F{0.96f, 0.035f, 0.065f, 1.00f}
                      : markIndex % 4 == 1 ? ccColor4F{0.60f, 0.008f, 0.025f, 1.00f}
                      : markIndex % 4 == 2 ? ccColor4F{1.00f, 0.12f, 0.08f, 1.00f}
                      : ccColor4F{0.30f, 0.004f, 0.018f, 1.00f});
                // Layered translucent strokes simulate a glow halo in preview.
                const float halo = mark.size * (1.8f + options.effects * 1.4f);
                drawing->drawDot(point, halo, glowColor);
                if (mark.flowing) {
                    // TIDAL WAVE-inspired flowing ribbons in the preview.
                    const float span = mark.size * 1.7f;
                    CCPoint previous{ point.x - span, point.y };
                    for (int segment = 1; segment <= 4; ++segment) {
                        const float t = static_cast<float>(segment) / 4.f;
                        const float x = point.x - span + t * span * 2.f;
                        const float y = point.y + std::sin(mark.phase + t * 3.14159f) * mark.size * 0.62f;
                        const CCPoint next{ x, y };
                        drawing->drawSegment(previous, next, accentWidth + options.effects * 1.4f, glowColor);
                        drawing->drawSegment(previous, next, accentWidth, suggestionColor);
                        previous = next;
                    }
                    drawing->drawDot(point, 0.8f + options.effects, flashColor);
                    drawing->drawDot(point, 0.45f + options.effects * 0.45f, coreColor);
                } else {
                    // GRIEF-inspired sharp diamond / cross motifs.
                    const float r = mark.size;
                    // Crimson outer diamond, bright red core and periodic flash rays.
                    drawing->drawSegment(
                        { point.x - r, point.y }, { point.x, point.y + r },
                        accentWidth + options.effects * 1.3f, glowColor
                    );
                    drawing->drawSegment(
                        { point.x - r, point.y }, { point.x, point.y + r },
                        accentWidth, suggestionColor
                    );
                    drawing->drawSegment(
                        { point.x, point.y + r }, { point.x + r, point.y },
                        accentWidth, suggestionColor
                    );
                    drawing->drawSegment(
                        { point.x + r, point.y }, { point.x, point.y - r },
                        accentWidth, suggestionColor
                    );
                    drawing->drawSegment(
                        { point.x, point.y - r }, { point.x - r, point.y },
                        accentWidth, suggestionColor
                    );
                    if (options.complexity > 0.45f) {
                        drawing->drawDot(point, 0.75f + options.effects, coreColor);
                    }
                }

                // Static flash/spark accents: spaced rhythmically, not at every point.
                if (options.effects > 0.35f && markIndex % 5 == 0) {
                    const float flash = mark.size * (1.4f + options.effects);
                    drawing->drawSegment(
                        {point.x - flash, point.y}, {point.x + flash, point.y},
                        0.55f + options.effects * 0.45f, flashColor
                    );
                    drawing->drawSegment(
                        {point.x, point.y - flash}, {point.x, point.y + flash},
                        0.55f + options.effects * 0.45f, flashColor
                    );
                }
                ++markIndex;
            }
            suggestedCount = static_cast<unsigned int>(suggestions.size());
        }

        // Flujo simple: elegir estilo, revisar el layout y pulsar GENERAR.

        auto generatePlate = CCLayerColor::create(
            tidal ? ccc4(5, 100, 135, 255) : ccc4(125, 12, 32, 255),
            panelWidth * 0.62f, 34.f
        );
        if (generatePlate) {
            generatePlate->setPosition({ panelWidth * 0.19f, 22.f });
            panel->addChild(generatePlate, 8);
            auto plateEdge = CCLayerColor::create(
                tidal ? ccc4(65, 235, 255, 255) : ccc4(255, 65, 85, 255),
                panelWidth * 0.62f, 2.f
            );
            if (plateEdge) {
                plateEdge->setPosition({ panelWidth * 0.19f, 54.f });
                panel->addChild(plateEdge, 9);
            }
        }

        auto generateMenu = CCMenu::create();
        generateMenu->setPosition({ 0.f, 0.f });
        auto generateLabel = CCLabelBMFont::create("DECORATE LEVEL", "bigFont.fnt");
        if (generateLabel) {
            generateLabel->setScale(0.48f);
            generateLabel->setColor(ccc3(255, 255, 255));
            auto generateButton = CCMenuItemLabel::create(
                generateLabel, this, menu_selector(IADecoEditorUI::onIADecoGenerate)
            );
            generateButton->setPosition({ panelWidth * 0.5f, 39.f });
            generateMenu->addChild(generateButton);
        }
        panel->addChild(generateMenu, 10);

        // Expose the local Ozzy assistant switch in the panel. The callback
        // already refreshes the preview and the setting is applied by the
        // planner when GENERAR is pressed.
        auto assistantMenu = CCMenu::create();
        assistantMenu->setPosition({ 0.f, 0.f });
        const bool ozzyEnabled = Mod::get()->getSettingValue<bool>("intelligent-assistant");
        auto assistantLabel = CCLabelBMFont::create(
            ozzyEnabled ? "OZZY IA: ON" : "OZZY IA: OFF", "goldFont.fnt"
        );
        if (assistantLabel) {
            assistantLabel->setScale(0.34f);
            assistantLabel->setColor(ozzyEnabled ? ccc3(95, 235, 185) : ccc3(155, 165, 180));
            auto assistantButton = CCMenuItemLabel::create(
                assistantLabel, this, menu_selector(IADecoEditorUI::onIADecoToggleAssistant)
            );
            assistantButton->setPosition({ panelWidth * 0.5f, 61.f });
            assistantMenu->addChild(assistantButton);
        }
        panel->addChild(assistantMenu, 10);

        auto footer = CCLabelBMFont::create("LIVE PREVIEW  |  YOUR LEVEL STAYS SAFE", "goldFont.fnt");
        if (footer) {
            footer->setAnchorPoint({ 0.5f, 0.5f });
            footer->setPosition({ panelWidth * 0.5f, 14.f });
            footer->setScale(0.27f);
            footer->setColor(ccc3(120, 145, 175));
            panel->addChild(footer, 5);
        }

        this->addChild(panel, 1001);
    }

    void refreshPanel() {
        if (auto existing = this->getChildByID("ia-deco-preview-panel"_spr)) {
            this->removeChild(existing, true);
        }
        this->onIADecoEditorButton(nullptr);
    }

    // Opens a dedicated, large preview after the player taps a style card.
    // It uses the same layout analysis and decoration planner as GENERAR.
    void openStylePreview(bool tidal) {
        if (auto oldPreview = this->getChildByID("ia-deco-style-preview"_spr))
            this->removeChild(oldPreview, true);
        auto editor = LevelEditorLayer::get();
        auto objects = editor ? editor->getAllObjects() : nullptr;
        const unsigned int count = objects ? objects->count() : 0;
        float left = std::numeric_limits<float>::max();
        float right = std::numeric_limits<float>::lowest();
        float bottom = std::numeric_limits<float>::max();
        float top = std::numeric_limits<float>::lowest();
        unsigned int validCount = 0;

        if (objects) {
            for (unsigned int i = 0; i < count; ++i) {
                auto object = static_cast<GameObject*>(objects->objectAtIndex(i));
                if (!object) continue;
                const auto rect = object->getObjectRect();
                if (!std::isfinite(rect.origin.x) || !std::isfinite(rect.origin.y) ||
                    !std::isfinite(rect.size.width) || !std::isfinite(rect.size.height) ||
                    rect.size.width <= 0.f || rect.size.height <= 0.f) continue;
                ++validCount;
                left = std::min(left, rect.origin.x);
                right = std::max(right, rect.origin.x + rect.size.width);
                bottom = std::min(bottom, rect.origin.y);
                top = std::max(top, rect.origin.y + rect.size.height);
            }
        }

        const auto win = CCDirector::sharedDirector()->getWinSize();
        const float w = std::max(280.f, std::min(680.f, win.width - 28.f));
        const float h = std::max(210.f, std::min(440.f, win.height - 28.f));
        auto overlay = CCLayerColor::create(ccc4(5, 8, 19, 250), w, h);
        if (!overlay) return;
        overlay->setID("ia-deco-style-preview"_spr);
        overlay->setPosition({ (win.width - w) * 0.5f, (win.height - h) * 0.5f });

        const ccColor3B accent = tidal ? ccc3(55, 225, 255) : ccc3(255, 55, 75);
        auto header = CCLayerColor::create(ccc4(17, 24, 43, 255), w - 2.f, 42.f);
        if (header) { header->setPosition({1.f, h - 43.f}); overlay->addChild(header, 1); }
        auto title = CCLabelBMFont::create(tidal ? "TIDAL WAVE // PREVIEW" : "GRIEF // PREVIEW", "bigFont.fnt");
        if (title) {
            title->setAnchorPoint({0.f, 0.5f});
            title->setPosition({16.f, h - 22.f});
            title->setScale(0.48f);
            title->setColor(accent);
            overlay->addChild(title, 5);
        }

        const float areaX = 14.f, areaY = 58.f;
        const float areaW = w - 28.f, areaH = h - 116.f;
        auto frame = CCLayerColor::create(ccc4(2, 5, 13, 255), areaW, areaH);
        if (frame) { frame->setPosition({areaX, areaY}); overlay->addChild(frame, 1); }

        auto drawing = CCDrawNode::create();
        if (drawing) {
            drawing->setPosition({areaX, areaY});
            overlay->addChild(drawing, 3);
            if (validCount > 0 && right - left >= 1.f && top - bottom >= 1.f) {
                const float mapW = areaW - 16.f, mapH = areaH - 16.f;
                const float sx = mapW / (right - left);
                const float sy = mapH / (top - bottom);
                std::vector<iadeco::PreviewPoint> mapped;
                mapped.reserve(std::min(validCount, 1200u));
                const unsigned int stride = std::max(1u, (validCount + 1199u) / 1200u);
                unsigned int ordinal = 0;
                for (unsigned int i = 0; i < count; ++i) {
                    auto object = static_cast<GameObject*>(objects->objectAtIndex(i));
                    if (!object) continue;
                    const auto r = object->getObjectRect();
                    if (!std::isfinite(r.origin.x) || !std::isfinite(r.origin.y) ||
                        !std::isfinite(r.size.width) || !std::isfinite(r.size.height) ||
                        r.size.width <= 0.f || r.size.height <= 0.f) continue;
                    const float cx = r.origin.x + r.size.width * 0.5f;
                    const float cy = r.origin.y + r.size.height * 0.5f;
                    const float px = 8.f + (cx - left) * sx;
                    const float py = 8.f + (cy - bottom) * sy;
                    const float rw = std::max(1.2f, r.size.width * sx);
                    const float rh = std::max(1.2f, r.size.height * sy);
                    const ccColor4F shadow{0.005f, 0.008f, 0.018f, 0.95f};
                    const ccColor4F edge = tidal
                        ? ccColor4F{0.08f, 0.58f, 0.78f, 1.f}
                        : ccColor4F{0.62f, 0.025f, 0.065f, 1.f};
                    const CCPoint a{px-rw*0.5f, py-rh*0.5f};
                    const CCPoint b{px+rw*0.5f, py+rh*0.5f};
                    drawing->drawSegment(a, {b.x,a.y}, 2.4f, shadow);
                    drawing->drawSegment({b.x,a.y}, b, 2.4f, shadow);
                    drawing->drawSegment(b, {a.x,b.y}, 2.4f, shadow);
                    drawing->drawSegment({a.x,b.y}, a, 2.4f, shadow);
                    drawing->drawSegment(a, {b.x,a.y}, 1.15f, edge);
                    drawing->drawSegment({b.x,a.y}, b, 1.15f, edge);
                    drawing->drawSegment(b, {a.x,b.y}, 1.15f, edge);
                    drawing->drawSegment({a.x,b.y}, a, 1.15f, edge);
                    if ((ordinal++ % stride) == 0) {
                        const float radius = std::clamp(std::max(r.size.width / (right-left) * 204.f,
                            r.size.height / (top-bottom) * 64.f) * 0.5f, 0.f, 14.f);
                        mapped.push_back({10.f + (cx-left)/(right-left)*204.f,
                                          6.f + (cy-bottom)/(top-bottom)*64.f, radius});
                    }
                }

                iadeco::Options opts;
                opts.style = tidal ? iadeco::Style::TidalWaveInspired : iadeco::Style::GriefInspired;
                opts.density = std::clamp(static_cast<float>(Mod::get()->getSettingValue<double>("density")), 0.f, 1.f);
                opts.effects = std::clamp(static_cast<float>(Mod::get()->getSettingValue<double>("effects")), 0.f, 1.f);
                opts.complexity = std::clamp(static_cast<float>(Mod::get()->getSettingValue<double>("complexity")), 0.f, 1.f);
                if (tidal) {
                    opts.density = std::max(opts.density, 0.72f);
                    opts.effects = std::max(opts.effects, 0.78f);
                    opts.complexity = std::max(opts.complexity, 0.72f);
                }
                opts.layoutWidth = right-left;
                opts.layoutHeight = top-bottom;
                const auto analysis = iadeco::analyzeLayout(mapped);
                if (Mod::get()->getSettingValue<bool>("intelligent-assistant"))
                    iadeco::applyIntelligentTuning(opts, analysis);
                const auto plan = iadeco::buildDecorationPlan(mapped, opts);
                const auto marks = iadeco::buildPreviewMarks(plan, opts);
                size_t index = 0;
                for (const auto& mark : marks) {
                    const CCPoint p{8.f + mark.position.x / 224.f * mapW,
                                    8.f + mark.position.y / 76.f * mapH};
                    const float radius = std::max(2.f, mark.size * 0.62f);
                    const ccColor4F glow = tidal
                        ? ccColor4F{0.04f, 0.62f, 1.f, 0.22f}
                        : ccColor4F{0.92f, 0.015f, 0.04f, 0.24f};
                    const ccColor4F core = tidal
                        ? (index % 3 == 0 ? ccColor4F{0.12f,1.f,0.9f,1.f}
                          : index % 3 == 1 ? ccColor4F{0.18f,0.62f,1.f,1.f}
                          : ccColor4F{0.65f,0.42f,1.f,1.f})
                        : ccColor4F{1.f,0.035f,0.075f,1.f};
                    drawing->drawDot(p, radius * 2.8f, glow);
                    if (tidal) {
                        CCPoint prev{p.x-radius*2.f,p.y};
                        for (int k=1;k<=5;++k) {
                            const float t=static_cast<float>(k)/5.f;
                            CCPoint next{p.x-radius*2.f+t*radius*4.f,
                                p.y+std::sin(mark.phase+t*3.14159f)*radius*0.8f};
                            drawing->drawSegment(prev,next,1.5f,glow);
                            drawing->drawSegment(prev,next,0.8f,core);
                            prev=next;
                        }
                    } else {
                        drawing->drawSegment({p.x-radius,p.y},{p.x,p.y+radius},1.4f,core);
                        drawing->drawSegment({p.x,p.y+radius},{p.x+radius,p.y},1.4f,core);
                        drawing->drawSegment({p.x+radius,p.y},{p.x,p.y-radius},1.4f,core);
                        drawing->drawSegment({p.x,p.y-radius},{p.x-radius,p.y},1.4f,core);
                    }
                    ++index;
                }
                auto countLabel = CCLabelBMFont::create(
                    (std::to_string(plan.size()) + " DECORATION ANCHORS").c_str(), "goldFont.fnt");
                if (countLabel) {
                    countLabel->setAnchorPoint({0.f,0.5f});
                    countLabel->setPosition({areaX+8.f, areaY+areaH-10.f});
                    countLabel->setScale(0.28f);
                    countLabel->setColor(accent);
                    overlay->addChild(countLabel, 6);
                }
            } else {
                auto empty = CCLabelBMFont::create("ADD A LAYOUT TO PREVIEW", "goldFont.fnt");
                if (empty) {
                    empty->setPosition({areaW*0.5f,areaH*0.5f});
                    empty->setScale(0.42f);
                    empty->setColor(ccc3(210,220,235));
                    drawing->addChild(empty);
                }
            }
        }

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        auto backLabel = CCLabelBMFont::create("BACK", "bigFont.fnt");
        auto generateLabel = CCLabelBMFont::create("GENERATE", "bigFont.fnt");
        if (backLabel) {
            backLabel->setScale(0.42f);
            auto back = CCMenuItemLabel::create(backLabel, this, menu_selector(IADecoEditorUI::onIADecoPreviewBack));
            back->setPosition({w*0.27f, 29.f});
            menu->addChild(back);
        }
        if (generateLabel) {
            generateLabel->setScale(0.48f);
            generateLabel->setColor(accent);
            auto generate = CCMenuItemLabel::create(generateLabel, this, menu_selector(IADecoEditorUI::onIADecoGenerate));
            generate->setPosition({w*0.72f, 29.f});
            menu->addChild(generate);
        }
        overlay->addChild(menu, 10);
        this->addChild(overlay, 1002);
    }

    void onIADecoPreviewBack(CCObject*) {
        if (auto preview = this->getChildByID("ia-deco-style-preview"_spr))
            this->removeChild(preview, true);
    }

    void onIADecoGrief(CCObject*) {
        Mod::get()->setSettingValue<std::string>("style", "GRIEF-inspired");
        this->openStylePreview(false);
    }

    void onIADecoTidal(CCObject*) {
        Mod::get()->setSettingValue<std::string>("style", "TIDAL WAVE-inspired");
        this->openStylePreview(true);
    }

    void onIADecoToggleAssistant(CCObject*) {
        const bool enabled = Mod::get()->getSettingValue<bool>("intelligent-assistant");
        Mod::get()->setSettingValue<bool>("intelligent-assistant", !enabled);
        this->refreshPanel();
    }

    void onIADecoGenerate(CCObject*) {
        auto editor = LevelEditorLayer::get();
        auto objects = editor ? editor->getAllObjects() : nullptr;
        if (!editor || !objects || objects->count() == 0) {
            FLAlertLayer::create(
                "IA-Deco | GENERAR",
                "Primero coloca tu layout en el editor. IA-Deco necesita objetos para detectar el area de decoracion.",
                "OK"
            )->show();
            return;
        }

        // Read exact, finite layout bounds. Invalid objects are skipped.
        std::vector<iadeco::PreviewPoint> mappedLayout;
        mappedLayout.reserve(std::min(objects->count(), 1200u));

        float left = std::numeric_limits<float>::max();
        float right = std::numeric_limits<float>::lowest();
        float bottom = std::numeric_limits<float>::max();
        float top = std::numeric_limits<float>::lowest();

        constexpr unsigned int kMaxLayoutObjects = 15000;
        const unsigned int objectCount = objects->count();
        if (objectCount >= kMaxLayoutObjects) {
            FLAlertLayer::create(
                "IA-Deco | LIMIT",
                "El nivel ya alcanzo el limite de 15.000 objetos. IA-Deco no agregara mas objetos para evitar superar el limite.",
                "OK"
            )->show();
            return;
        }
        unsigned int validObjectCount = 0;
        for (unsigned int i = 0; i < objectCount; ++i) {
            auto object = static_cast<GameObject*>(objects->objectAtIndex(i));
            if (!object) continue;
            const auto rect = object->getObjectRect();
            if (!std::isfinite(rect.origin.x) || !std::isfinite(rect.origin.y) ||
                !std::isfinite(rect.size.width) || !std::isfinite(rect.size.height) ||
                rect.size.width <= 0.f || rect.size.height <= 0.f) continue;
            ++validObjectCount;
            const float l = rect.origin.x;
            const float r = rect.origin.x + rect.size.width;
            const float b = rect.origin.y;
            const float t = rect.origin.y + rect.size.height;
            left = std::min(left, l);
            right = std::max(right, r);
            bottom = std::min(bottom, b);
            top = std::max(top, t);
            // Sampling is performed after bounds are known, using valid-object ordinals.
        }

        const float layoutWidth = right - left;
        const float layoutHeight = top - bottom;
        if (validObjectCount == 0 || !std::isfinite(layoutWidth) ||
            !std::isfinite(layoutHeight) || layoutWidth < 70.f || layoutHeight < 35.f) {
            FLAlertLayer::create(
                "IA-Deco | GENERAR",
                "El layout es demasiado pequeno para generar una propuesta segura. Agrega mas estructura y vuelve a probar.",
                "OK"
            )->show();
            return;
        }

        // Keep a compact sample for the planner, but retain every valid
        // original object for collision checks. Sampling alone can miss a
        // nearby block in dense layouts and allow generated details to overlap it.
        mappedLayout.clear();
        std::vector<iadeco::PreviewPoint> allOccupiedLayout;
        allOccupiedLayout.reserve(validObjectCount);
        const unsigned int sampleStride = std::max(1u, (validObjectCount + 1199u) / 1200u);
        mappedLayout.reserve(std::min(validObjectCount, 1200u));
        unsigned int validOrdinal = 0;
        for (unsigned int i = 0; i < objectCount; ++i) {
            auto object = static_cast<GameObject*>(objects->objectAtIndex(i));
            if (!object) continue;
            const auto rect = object->getObjectRect();
            if (!std::isfinite(rect.origin.x) || !std::isfinite(rect.origin.y) ||
                !std::isfinite(rect.size.width) || !std::isfinite(rect.size.height) ||
                rect.size.width <= 0.f || rect.size.height <= 0.f) continue;
            const float cx = rect.origin.x + rect.size.width * 0.5f;
            const float cy = rect.origin.y + rect.size.height * 0.5f;
            const float footprint = std::clamp(std::max(
                rect.size.width / layoutWidth * 204.f,
                rect.size.height / layoutHeight * 64.f
            ) * 0.5f, 0.f, 14.f);
            const iadeco::PreviewPoint occupiedPoint{
                10.f + ((cx - left) / layoutWidth) * 204.f,
                6.f + ((cy - bottom) / layoutHeight) * 64.f,
                footprint
            };
            allOccupiedLayout.push_back(occupiedPoint);
            const bool sample = (validOrdinal++ % sampleStride) == 0;
            if (sample) mappedLayout.push_back(occupiedPoint);
        }

        const auto style = Mod::get()->getSettingValue<std::string>("style");
        const bool tidal = style == "TIDAL WAVE-inspired";
        iadeco::Options options;
        options.style = tidal ? iadeco::Style::TidalWaveInspired : iadeco::Style::GriefInspired;
        options.density = std::clamp(static_cast<float>(Mod::get()->getSettingValue<double>("density")), 0.f, 1.f);
        options.effects = std::clamp(static_cast<float>(Mod::get()->getSettingValue<double>("effects")), 0.f, 1.f);
        options.complexity = std::clamp(static_cast<float>(Mod::get()->getSettingValue<double>("complexity")), 0.f, 1.f);
        // Tidal Wave needs a stronger layered baseline than the neutral preset.
        // Keep the user's settings as minimums, then let Ozi tune the layout.
        if (tidal) {
            options.density = std::max(options.density, 0.72f);
            options.effects = std::max(options.effects, 0.78f);
            options.complexity = std::max(options.complexity, 0.72f);
        }
        options.layoutWidth = layoutWidth;
        options.layoutHeight = layoutHeight;

        // The local intelligent planner analyzes occupied/empty layout zones.
        // It is deterministic and runs offline; it is not a cloud or conscious AI.
        const auto analysis = iadeco::analyzeLayout(mappedLayout);
        const bool assistantEnabled = Mod::get()->getSettingValue<bool>("intelligent-assistant");
        if (assistantEnabled) iadeco::applyIntelligentTuning(options, analysis);

        // Use the same planner as the on-screen preview so the proposal and
        // generated positions are based on one shared layout-aware plan.
        const auto proposedPlan = iadeco::buildDecorationPlan(mappedLayout, options);
        // Reject anchor points that collide with any original object, including
        // objects omitted from the planner's performance-oriented sample.
        std::vector<iadeco::PreviewPoint> plan;
        plan.reserve(proposedPlan.size());
        for (const auto& candidate : proposedPlan) {
            bool clear = true;
            for (const auto& occupied : allOccupiedLayout) {
                const float dx = candidate.x - occupied.x;
                const float dy = candidate.y - occupied.y;
                const float safeRadius = std::clamp(occupied.radius, 0.f, 14.f) + 1.65f;
                if (dx * dx + dy * dy < safeRadius * safeRadius) {
                    clear = false;
                    break;
                }
            }
            if (clear) plan.push_back(candidate);
        }

        // Reserve capacity for every possible object in a cluster, a bridge,
        // and a Pulse trigger. Six details per anchor is the current maximum;
        // one bridge and one trigger per anchor are reserved conservatively.
        // This keeps the final level at or below 15,000 objects, not just the
        // original layout.
        constexpr unsigned int kMaxTotalLevelObjects = 15000;
        const unsigned int availableSlots = kMaxTotalLevelObjects - objectCount;
        const size_t maxSafeAnchors = static_cast<size_t>(availableSlots / 8u);
        if (plan.size() > maxSafeAnchors) plan.resize(maxSafeAnchors);

        int created = 0;
        int pulseTriggersCreated = 0;
        // All generated decoration shares a fresh group so native Pulse
        // triggers can flash the complete visual layer as the player advances.
        const int decorationGroupID = editor->getNextFreeGroupID({});
        const auto addToDecorationGroup = [&](GameObject* object) {
            if (object && decorationGroupID > 0) {
                editor->addObjectToGroup(object, decorationGroupID);
            }
        };
        // Secondary pieces must also respect the original layout. The main
        // anchor is already filtered by buildDecorationPlan, but its layered
        // accents used to be placed blindly and could land inside nearby blocks.
        // Track generated positions as well as original blocks. This prevents
        // accents from stacking on top of earlier clusters in dense layouts.
        std::vector<iadeco::PreviewPoint> generatedFootprints;
        generatedFootprints.reserve(plan.size() * 4u);
        const auto canPlaceDetail = [&](float normalizedX, float normalizedY) {
            for (const auto& occupied : allOccupiedLayout) {
                const float dx = occupied.x - normalizedX;
                const float dy = occupied.y - normalizedY;
                const float safeRadius = std::clamp(occupied.radius, 0.f, 14.f) + 1.65f;
                if (dx * dx + dy * dy < safeRadius * safeRadius) {
                    return false;
                }
            }
            for (const auto& placed : generatedFootprints) {
                const float dx = placed.x - normalizedX;
                const float dy = placed.y - normalizedY;
                if (dx * dx + dy * dy < 2.35f * 2.35f) {
                    return false;
                }
            }
            return true;
        };
        const auto registerGenerated = [&](float normalizedX, float normalizedY) {
            generatedFootprints.push_back({ normalizedX, normalizedY, 1.15f });
        };
        // buildDecorationPlan already applies spacing and caps the plan at
        // 220 anchors. Secondary details are independently collision-checked.
        for (size_t i = 0; i < plan.size(); ++i) {
            const float x = left + ((plan[i].x - 10.f) / 204.f) * layoutWidth;
            const float y = bottom + ((plan[i].y - 6.f) / 64.f) * layoutHeight;
            // Derive palette and motif rhythm from geometry, not vector order.
            const float motifCoordinate = plan[i].x * 0.82f + plan[i].y * 0.18f;
            const int patternStep = static_cast<int>(std::floor(motifCoordinate / 5.f));

            // Deliberately use only the known decorative object IDs already
            // used by this prototype; vary the sequence by the selected preset.
            int objectID = 134;
            if (tidal) {
                switch (patternStep % 4) {
                    case 0: objectID = 157; break;
                    case 1: objectID = 134; break;
                    case 2: objectID = 150; break;
                    default: objectID = 97; break;
                }
            } else {
                switch (patternStep % 5) {
                    case 0: objectID = 134; break;
                    case 1: objectID = 97; break;
                    case 2: objectID = 150; break;
                    case 3: objectID = 87; break;
                    default: objectID = 53; break;
                }
            }

            auto added = editor->createObject(objectID, { x, y }, false);
            if (added) {
                ++created;
                addToDecorationGroup(added);
                registerGenerated(plan[i].x, plan[i].y);

                // Apply a deliberate ocean palette to the actual level objects.
                // This is real saved object color, not a preview-only tint.
                cocos2d::ccColor3B anchorColor;
                cocos2d::ccColor3B glowColor;
                if (tidal) {
                    // Eight-color tropical ocean palette: cyan, electric blue,
                    // turquoise, aqua, violet, coral and pearl highlights.
                    switch (patternStep % 8) {
                        case 0: anchorColor = ccc3(35, 235, 255); break;
                        case 1: anchorColor = ccc3(35, 125, 255); break;
                        case 2: anchorColor = ccc3(40, 255, 205); break;
                        case 3: anchorColor = ccc3(120, 95, 255); break;
                        case 4: anchorColor = ccc3(255, 105, 185); break;
                        case 5: anchorColor = ccc3(255, 190, 85); break;
                        case 6: anchorColor = ccc3(180, 255, 245); break;
                        default: anchorColor = ccc3(235, 250, 255); break;
                    }
                    glowColor = (patternStep % 4 == 0) ? ccc3(105, 250, 255)
                        : (patternStep % 4 == 1) ? ccc3(100, 135, 255)
                        : (patternStep % 4 == 2) ? ccc3(75, 255, 205)
                        : ccc3(220, 125, 255);
                } else {
                    switch (patternStep % 4) {
                        case 0: anchorColor = ccc3(245, 35, 58); break;
                        case 1: anchorColor = ccc3(120, 8, 25); break;
                        case 2: anchorColor = ccc3(255, 92, 70); break;
                        default: anchorColor = ccc3(205, 18, 38); break;
                    }
                    glowColor = (patternStep % 2 == 0) ? ccc3(255, 70, 75) : ccc3(160, 8, 30);
                }
                added->setObjectColor(anchorColor);
                // Use Geometry Dash's native object glow, not a fake UI-only
                // highlight. Sparse glow keeps the mobile editor responsive.
                if (patternStep % 3 == 0) {
                    added->addEmptyGlow();
                    added->setGlowColor(glowColor);
                    added->setGlowOpacity(static_cast<unsigned char>(
                        105.f + options.effects * 125.f
                    ));
                }

                // Vary the anchor object itself, not only its surrounding accents.
                // This gives each generated cluster a different silhouette while
                // keeping the variation deterministic and reproducible.
                const float anchorPhase = motifCoordinate * (tidal ? 0.122f : 0.186f);
                const float anchorWave = 0.5f + 0.5f * std::sin(anchorPhase);
                const float anchorScale = (0.72f + options.complexity * 0.28f) *
                    (0.88f + anchorWave * 0.24f);
                added->setScale(anchorScale);
                added->setRotation(
                    (tidal ? -12.f : 45.f) +
                    std::sin(anchorPhase * (tidal ? 0.7f : 1.1f)) *
                    (tidal ? 18.f : 12.f)
                );

                // Build each suggestion as a small layered composition instead
                // of leaving one isolated decorative object at every anchor.
                // These are native GD objects, so they remain editable in the
                // editor and are saved with the level.
                // Give every cluster a slightly different rhythm so the
                // result does not look like identical stamps repeated in rows.
                const float phase = motifCoordinate * (tidal ? 0.146f : 0.222f);
                const float variation = 0.88f + 0.24f * (0.5f + 0.5f * std::sin(phase));
                const float detailScale =
                    (0.38f + options.complexity * 0.22f) * variation;
                const float offsetX =
                    std::max(1.5f, layoutWidth / 204.f * 1.35f) * variation;
                const float offsetY =
                    std::max(1.5f, layoutHeight / 64.f * 1.35f) *
                    (0.92f + 0.16f * (0.5f + 0.5f * std::cos(phase)));

                const int accentA = tidal ? 150 : 97;
                const int accentB = tidal ? 97 : 87;
                const float angleVariation = std::sin(phase) * 9.f;

                const float normalizedOffsetX = offsetX / layoutWidth * 204.f;
                const float normalizedOffsetY = offsetY / layoutHeight * 64.f;
                const float accentOneX = plan[i].x - normalizedOffsetX;
                const float accentOneY = plan[i].y + normalizedOffsetY;
                if (canPlaceDetail(accentOneX, accentOneY)) {
                    auto accentOne = editor->createObject(
                        accentA, { x - offsetX, y + offsetY }, false
                    );
                    if (accentOne) {
                        addToDecorationGroup(accentOne);
                        accentOne->setScale(detailScale);
                        accentOne->setRotation((tidal ? -24.f : 45.f) + angleVariation);
                        accentOne->setObjectColor(tidal
                            ? (patternStep % 4 == 0 ? ccc3(80, 255, 225)
                              : patternStep % 4 == 1 ? ccc3(105, 145, 255)
                              : patternStep % 4 == 2 ? ccc3(255, 125, 195)
                              : ccc3(255, 205, 105))
                            : (patternStep % 2 == 0 ? ccc3(255, 65, 72) : ccc3(145, 8, 28)));
                        if (options.effects > 0.68f && patternStep % 7 == 0) {
                            accentOne->addEmptyGlow();
                            accentOne->setGlowColor(tidal ? ccc3(105, 250, 255) : ccc3(255, 80, 85));
                            accentOne->setGlowOpacity(145);
                        }
                        registerGenerated(accentOneX, accentOneY);
                        ++created;
                    }
                }

                const float accentTwoX = plan[i].x + normalizedOffsetX;
                const float accentTwoY = plan[i].y - normalizedOffsetY;
                if (canPlaceDetail(accentTwoX, accentTwoY)) {
                    auto accentTwo = editor->createObject(
                        accentB, { x + offsetX, y - offsetY }, false
                    );
                    if (accentTwo) {
                        addToDecorationGroup(accentTwo);
                        accentTwo->setScale(detailScale);
                        accentTwo->setRotation((tidal ? 24.f : -45.f) - angleVariation);
                        accentTwo->setObjectColor(tidal
                            ? (patternStep % 4 == 0 ? ccc3(185, 255, 255)
                              : patternStep % 4 == 1 ? ccc3(65, 220, 255)
                              : patternStep % 4 == 2 ? ccc3(175, 125, 255)
                              : ccc3(95, 255, 175))
                            : (patternStep % 3 == 0 ? ccc3(255, 125, 95) : ccc3(190, 12, 35)));
                        registerGenerated(accentTwoX, accentTwoY);
                        ++created;
                    }
                }

                // A third, smaller center detail is reserved for higher
                // complexity so the setting changes the actual level output.
                if (options.complexity >= 0.65f) {
                    const float detailX = plan[i].x;
                    const float detailY = plan[i].y + normalizedOffsetY * 1.8f;
                    if (canPlaceDetail(detailX, detailY)) {
                        auto centerDetail = editor->createObject(
                            tidal ? 134 : 53,
                            { x, y + offsetY * 1.8f }, false
                        );
                        if (centerDetail) {
                            addToDecorationGroup(centerDetail);
                            centerDetail->setScale(0.32f + options.complexity * 0.12f);
                            centerDetail->setRotation((tidal ? 0.f : 45.f) + angleVariation * 0.5f);
                            // Finish the center layer with the same controlled
                            // palette; otherwise the small detail stays default white.
                            centerDetail->setObjectColor(
                                tidal ? ccc3(220, 255, 255) : ccc3(255, 105, 90)
                            );
                            if (options.effects > 0.82f && patternStep % 9 == 0) {
                                centerDetail->addEmptyGlow();
                                centerDetail->setGlowColor(
                                    tidal ? ccc3(120, 245, 255) : ccc3(255, 75, 80)
                                );
                                centerDetail->setGlowOpacity(120);
                            }
                            registerGenerated(detailX, detailY);
                            ++created;
                        }
                    }
                }

                // Tidal-only micro fins create a more sculpted, multi-layer
                // ocean cluster. They are deliberately sparse and collision
                // checked so they read as designed accents, not random spam.
                if (tidal && options.complexity >= 0.72f && patternStep % 2 == 0) {
                    const float finOffsetX = normalizedOffsetX * 1.75f;
                    const float finOffsetY = normalizedOffsetY * 0.42f;
                    const float finScale = 0.24f + options.complexity * 0.12f;
                    const float finLeftX = plan[i].x - finOffsetX;
                    const float finLeftY = plan[i].y - finOffsetY;
                    if (canPlaceDetail(finLeftX, finLeftY)) {
                        auto fin = editor->createObject(157,
                            { x - offsetX * 1.75f, y - offsetY * 0.42f }, false);
                        if (fin) {
                            addToDecorationGroup(fin);
                            fin->setScale(finScale);
                            fin->setRotation(-38.f + angleVariation);
                            fin->setObjectColor(ccc3(55, 225, 255));
                            if (patternStep % 10 == 0) {
                                fin->addEmptyGlow();
                                fin->setGlowColor(ccc3(70, 220, 255));
                                fin->setGlowOpacity(125);
                            }
                            registerGenerated(finLeftX, finLeftY);
                            ++created;
                        }
                    }
                    const float finRightX = plan[i].x + finOffsetX;
                    const float finRightY = plan[i].y + finOffsetY;
                    if (canPlaceDetail(finRightX, finRightY)) {
                        auto fin = editor->createObject(150,
                            { x + offsetX * 1.75f, y + offsetY * 0.42f }, false);
                        if (fin) {
                            addToDecorationGroup(fin);
                            fin->setScale(finScale * 0.92f);
                            fin->setRotation(38.f - angleVariation);
                            fin->setObjectColor(ccc3(135, 115, 255));
                            registerGenerated(finRightX, finRightY);
                            ++created;
                        }
                    }
                }
            }
        }

        // Connect nearby Tidal anchors with small tangent-aligned bridge pieces.
        // The previous generator decorated every anchor as an isolated cluster;
        // these links create readable flowing bands across short contour gaps.
        if (tidal && plan.size() > 1) {
            for (size_t i = 1; i < plan.size() && created < 14900; ++i) {
                const auto& a = plan[i - 1];
                const auto& b = plan[i];
                const float dxWorld = (b.x - a.x) * layoutWidth / 204.f;
                const float dyWorld = (b.y - a.y) * layoutHeight / 64.f;
                const float distance = std::sqrt(dxWorld * dxWorld + dyWorld * dyWorld);
                // Do not bridge unrelated branches or long empty gaps.
                if (distance < 4.0f || distance > 15.0f) continue;

                const float angle = std::atan2(dyWorld, dxWorld) * 57.2957795f;
                const float midX = (a.x + b.x) * 0.5f;
                const float midY = (a.y + b.y) * 0.5f;
                if (!canPlaceDetail(midX, midY)) continue;

                const float worldX = left + ((midX - 10.f) / 204.f) * layoutWidth;
                const float worldY = bottom + ((midY - 6.f) / 64.f) * layoutHeight;
                auto bridge = editor->createObject(
                    (i % 2 == 0) ? 157 : 150, { worldX, worldY }, false
                );
                if (!bridge) continue;

                addToDecorationGroup(bridge);
                bridge->setScale(std::clamp(0.20f + options.complexity * 0.10f, 0.20f, 0.30f));
                bridge->setRotation(angle);
                bridge->setObjectColor((i % 3 == 0)
                    ? ccc3(180, 255, 255)
                    : (i % 3 == 1 ? ccc3(55, 220, 255) : ccc3(100, 145, 255)));
                if (options.effects > 0.72f && i % 5 == 0) {
                    bridge->addEmptyGlow();
                    bridge->setGlowColor(ccc3(100, 235, 255));
                    bridge->setGlowOpacity(105);
                }
                registerGenerated(midX, midY);
                ++created;
            }
        }

        // Native Pulse triggers are placed along the decorated contour.
        // They activate in level order and pulse the generated group together.
        // This is progression-synced; exact music-beat detection is separate
        // because BPM and song offset vary between levels.
        if (created > 0 && decorationGroupID > 0) {
            for (size_t i = 0; i < plan.size(); i += 2) {
                const float triggerX = left + ((plan[i].x - 10.f) / 204.f) * layoutWidth;
                const float triggerY = bottom + ((plan[i].y - 6.f) / 64.f) * layoutHeight;
                auto pulseObject = editor->createObject(1006, { triggerX, triggerY }, false);
                auto pulse = static_cast<EffectGameObject*>(pulseObject);
                if (!pulse) continue;
                pulse->setTargetID(decorationGroupID);
                pulse->m_pulseTargetType = 1; // Group target
                pulse->m_pulseMode = 0;       // Color pulse
                pulse->m_triggerTargetColor = tidal
                    ? (i % 4 == 0 ? ccc3(205, 255, 255) : ccc3(80, 235, 255))
                    : ccc3(255, 65, 78);
                pulse->m_fadeInDuration = 0.035f;
                pulse->m_holdDuration = 0.045f;
                pulse->m_fadeOutDuration = 0.20f;
                ++pulseTriggersCreated;
            }
        }

        if (created == 0) {
            FLAlertLayer::create(
                "IA-Deco | GENERAR",
                "No se pudo crear ningun objeto de la propuesta. Prueba con otro layout o vuelve a intentarlo.",
                "OK"
            )->show();
            return;
        }

        const std::string message =
            "Se agregaron " + std::to_string(created) +
            " objetos decorativos en capas con paleta de color aplicada y " +
            std::to_string(pulseTriggersCreated) + " pulsos automaticos por recorrido. "
            "Analisis local: " + analysis.summary + ". "
            "Los pulsos siguen el avance del nivel; la sincronizacion exacta por BPM y offset musical aun no esta implementada.";
        FLAlertLayer::create("IA-Deco | BETA GENERADA", message, "OK")->show();
        log::info("IA-Deco: generated {} preview-matched objects ({})", created, tidal ? "TIDAL WAVE" : "GRIEF");
    }
};
