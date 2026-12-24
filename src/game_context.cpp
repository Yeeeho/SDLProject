#include "pch.h"

#include "game_context.h"
#include "texture.h"
#include "animation.h"
#include "render.h"
#include "game_state.h"
#include "map.h"
#include "object_manager.h"
#include "scenario.h"
#include "turn.h"
#include "ui.h"
#include "event_context.h"
#include "skill/skill.h"
#include "game_event.h"

GameContext::GameContext()
{
    mSpsm = new SpriteSheetManager();
    mAnim = new AnimationManager(mSpsm);
    mRenderM = new RenderManager();
    mScm = new ScenarioManager(this);
    mTurnm = new TurnManager(this);
    mMapm = new MapManager(this);
    mObjm = new ObjectManager(this);
    mUim = new UIManager(*this);
    mSkm = new SkillManager(*this);
    mGsm = new GameStateManager();
    mEvm = new EventManager(this);

    mEvCtx = new EventContext();
}
