#include "pch.h"

#include "game_event.h"
#include "map.h"
#include "game_context.h"
#include "object_manager.h"

EventManager::EventManager(GameContext *gctx)
{
    mGctx = gctx;
}

void EventManager::DispatchEvent(GameEventContext* gectx) 
{
    //이벤트를 발생시키고 동시에 핸들링을 해준다. 근데 이게 맞는건가
    mGeCtxQueue.push(gectx);
    SDL_Log("[INFO] event manager: game event dispatched");

    HandleGameEvent();
}

bool EventManager::HandleGameEvent()
{
    if (mGeCtxQueue.empty()) return false;

    GameEventContext* gectx = mGeCtxQueue.front();
    
    EventTarget target = gectx->mTarget;
    bool eventHandled = false;

    if (target == EventTarget::Submap) eventHandled = mGctx->mMapm->mSubMap->HandleGameEvent(gectx);
    else if (target == EventTarget::Overmap) eventHandled = mGctx->mMapm->mOverMap->HandleGameEvent(gectx); 
    // else if (target == EventTarget::Citymap) eventHandled = mGctx->mMapm->mCityMap->HandleGameEvent(gectx);

    //큐 앞부분 버리기
    mGeCtxQueue.pop();
    delete gectx;
    gectx = nullptr;

    SDL_Log("[INFO] Event manager: game event handled");
    return eventHandled;
}

GameEvent::GameEvent(GameContext *gctx)
{
    mGctx = gctx;
}

MapEvent::MapEvent(GameContext *gctx) : GameEvent(gctx)
{
}

MapEvent::MapEvent(GameContext *gctx, GameEventContext *evctx) : GameEvent(gctx)
{
    mGeCtx = evctx;
}

MapEvent::MapEvent(GameContext *gctx, SkillContext *skctx) : GameEvent(gctx)
{
    mSkCtx = skctx;
}

void MapEvent::SetSkillCtx(SkillContext *skctx)
{
    mSkCtx = skctx;
}

void MapEvent::Trigger()
{
    if (mGeCtx) mGctx->mEvm->DispatchEvent(mGeCtx);
    if (mSkCtx) mGctx->mObjm->QueueSkillCtx(mSkCtx); 
}

GameEventContext::GameEventContext(EventTarget evt, EventDetail evd )
{
    mTarget = evt; mDetail = evd;
}
