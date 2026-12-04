#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <alphalaneous.editor-touch-api/Events.hpp>
#include <nwo5.silly-api/include.hpp>
#include "settings.hpp"

using namespace nwo5::prelude;
using namespace geode::prelude;

enum class LockAxis {
    None,
    X,
    Y
};

static auto& getLockState() {
    static struct {
        bool moving = false;
        LockAxis axis = LockAxis::None;

        bool locked() const {
            return moving && axis != LockAxis::None;
        }

        void updateAxis() {
            axis = LockAxis::None;

            if (moving && !selection::empty() && GameManager::get()->getGameVariable(GameVar::FreeMove) && !GameManager::get()->getGameVariable(GameVar::EnableSnap)) {
                const auto xDown = misc::modifierDown(KeyboardModifier::Super);
                const auto yDown = misc::modifierDown(KeyboardModifier::Control);

                if (xDown ^ yDown) {
                    if (xDown) {
                        axis = LockAxis::X;
                    }
                    else if (yDown) {
                        axis = LockAxis::Y;
                    }
                }
            }
        }
     } val;
    return val;
}

class $modify(EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) {
            return false;
        }

        this->addEventListener(alpha::editor_touch::events::BeginFreeMove(), [this] (CCTouch*&) {
            getLockState().moving = true;
            getLockState().updateAxis();
        });
        this->addEventListener(alpha::editor_touch::events::FinishFreeMove(), [this] (CCTouch*&, bool&) {
            getLockState().moving = false;
            getLockState().updateAxis();
        });
        
        return true;
    }
    void moveObject(GameObject* object, CCPoint offset) {
        if (!object->m_isSelected || !getLockState().locked()) {
            return EditorUI::moveObject(object, offset);
        }

        if (getLockState().axis == LockAxis::X) {
            offset.y = 0.0f;
        }
        else if (getLockState().axis == LockAxis::Y) {
            offset.x = 0.0f;
        }

        EditorUI::moveObject(object, offset);
    }
};

class $modify(LevelEditorLayer) {
    void updateEditor(float dt) {
        getLockState().updateAxis();

        LevelEditorLayer::updateEditor(dt);
    }
    void updateDebugDraw() {
        LevelEditorLayer::updateDebugDraw();

        if (!getLockState().locked()) {
            return;
        }
        
        const auto bounds = object::bounds(selection::get(), true);
        const auto center = editor::center(false);
        const auto size = editor::size(false);

        if (getLockState().axis == LockAxis::X) {
            for (const auto y : {bounds.getMinY(), bounds.getMaxY()}) {
                m_debugDrawNode->drawSegment(
                    {center.x - size.width / 2, y}, {center.x + size.width / 2, y},
                    1.0f / editor::zoom(), nwo5::utils::getChroma(2.0f, 0.0f, 0.5f)
                );
            }
        }
        else if (getLockState().axis == LockAxis::Y) {
            for (const auto x : {bounds.getMinX(), bounds.getMaxX()}) {
                m_debugDrawNode->drawSegment(
                    {x, center.y - size.height / 2}, {x, center.y + size.height / 2},
                    1.0f / editor::zoom(), nwo5::utils::getChroma(2.0f, 0.0f, 0.5f)
                );
            }
        }
    }
};