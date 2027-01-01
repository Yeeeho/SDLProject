#include "pch.h"

#include <string>

#include "system/system.h"
#include "game_context.h"
#include "object_manager.h"
#include "ui.h"
#include "turn.h"
#include "skill/skill.h"
#include "combat.h"
#include "map.h"
#include "entity.h"
#include "ai.h"

TurnManager::TurnManager(GameContext *gc)
{
    mGc = gc;
}

void TurnManager::Enter(Map *map)
{
    SDL_Log("turnmanager enter map");

    mCurrentMap = map;
    if (mCurrentMap->mCurrentTurn == 0) {
        if (mCurrentMap->mMapType == MapType::SubMap) UpdateTurn();
        if (mCurrentMap->mMapType == MapType::OverMap) UpdateGlobalTurn();
    } 
}

void TurnManager::HandleEvent(SDL_Event &e, float mx, float my)
{
    if (e.type != SDL_EVENT_KEY_DOWN || e.key.key != SDLK_SPACE) return;
    if (mCurrentMap->mMapType == MapType::SubMap) UpdateTurn();
    if (mCurrentMap->mMapType == MapType::OverMap) UpdateGlobalTurn();
}

void TurnManager::Update()
{
}

void TurnManager::IncTurn()
{
    using namespace std;
    string message = "current turn: " + to_string(mSubMapTurn);
    SDL_Log(message.c_str());
}

void TurnManager::IncCurMapTurn()
{
    mCurrentMap->mCurrentTurn += 1;
    SDL_Log("current map turn: %d", mCurrentMap->mCurrentTurn);
}

int TurnManager::GetCurMapTurn()
{
    return mCurrentMap->mCurrentTurn;
}

void TurnManager::IncGlobalTurn()
{
    mGlobalTurn += 1;
    
    std::string gt = std::to_string(mGlobalTurn);
    std::string message = "current global turn: " + gt;
    SDL_Log(message.c_str());
}

int TurnManager::GetGlobalTurn()
{
    return mGlobalTurn;
}

void TurnManager::TakeTurn(Entity *ent)
{
    EntityManager* entm = mGc->mObjm->mEntm;
    //old
    // entm->FocusEntity(*mGc, mGc->mMapm->mCurrentMap, ent);

    mCurrentTarget = ent;
    mPrevTarget = ent;

    SDL_Color tc;
    if (ent->mDemeanor == Demeanor::Friendly) tc = {0x40, 0xB0, 0x40, 0xFF};
    else if (ent->mDemeanor == Demeanor::Hostile) tc = {0xB0, 0x40, 0x40, 0xFF};
    else if (ent->mDemeanor == Demeanor::Neutral) tc = {0xB0, 0xB0, 0x40, 0xFF};

    std::string message = ent->mName + "의 차례입니다!";
    mGc->mUim->mLogUI->AddMessage(message, tc);

    //초기화
    entm->mFocusedEnt = nullptr;
    entm->mPrevFocusedEnt = nullptr;
    mGc->mSkm->mIsSkillReady = false;
    mGc->mSkm->SetActor(nullptr);

    //npc일때
    if (!ent->mIsPawn) {
        AI* ai = entm->mEntAI;
        mGc->mUim->mFocusIcon->mIsRender = true;
        mGc->mUim->mFocusIcon->SetRenderTarget(ent, &ent->mDemeanor);
        ai->TakeTurn(mGc, (Npc*) ent);
    }
}

void TurnManager::ClearTargets()
{
    mCurrentTarget = nullptr;
    mPrevTarget = nullptr;
}

void TurnManager::UpdateEntityQueue()
{
    if (!mIsQueueUpdate) return;

    SDL_Log("submap turn manager: updating entity queue");

    mIsQueueUpdate = false;
}

void TurnManager::UpdateTurn()
{
    //맵에 아무도 없는 경우
    if (mCurrentMap->mPawns.empty() && mCurrentMap->mNpcs.empty()) {
        SDL_Log("nobody's existing on map!");
        return;
    }

    Entity* target {nullptr};
    //pc가 턴을 모두 잡은 뒤에야 적이 턴을 잡는다.
    //TODO: 플레이어가 임의로 큐를 설정할 수 있게 만들어야함
    
    //턴당 회복
    CombatHelper ch;


    //일단 턴 시작하자마자 업데이트를 돌린다.
    //pc턴 업데이트
    for (Entity* p : mCurrentMap->mPawns) {
        Pawn* pawn = (Pawn*) p;
        //나중에 로직이 늘어나면 래핑이 필요할수도 있겠는걸
        ch.RegenEntity(pawn, *mGc);
    }


    //npc턴 업데이트
    for (Entity* ent : mCurrentMap->mNpcs) {
        Npc* npc = (Npc*) ent;
        ch.RegenEntity(ent, *mGc);
        mGc->mObjm->mEntm->mEntAI->UpdateSkillQueue(mGc, npc);
    }

    while (true) {
        if (mPawnIdx < (int) mCurrentMap->mPawns.size()) {
            //pc가 턴을 잡음
            IncCurMapTurn();
            SDL_Log("turn manager: target set to pawn");
            target = mCurrentMap->mPawns[mPawnIdx];
            mPawnIdx += 1;
            TakeTurn(target);
            break;
        }
        else if (mNpcIdx < (int) mCurrentMap->mNpcs.size()) {
            //npc가 턴을 잡음
            IncCurMapTurn();
            SDL_Log("turn manager: target set to npc");
            target = mCurrentMap->mNpcs[mNpcIdx];
            mNpcIdx += 1;
            TakeTurn(target);
        } 
        else {
            //모두가 턴을 잡음
            SDL_Log("turn manager: everybody took their turn boi");
            mPawnIdx = 0;
            mNpcIdx = 0;

            if (mCurrentMap->mPawns.empty()) {
                //아군이 맵에 없는 경우 반복문을 탈출한다.
                break;
            }
        }
    }
}

void TurnManager::UpdateGlobalTurn()
{
    IncGlobalTurn();
}
