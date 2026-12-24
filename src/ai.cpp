#include "pch.h"

#include "math.h"
#include "shape/point.h"
#include "ai.h"
#include "object_manager.h"
#include "game_context.h"
#include "system/system.h"
#include "system/game_json.h"
#include "system/game_random.h"
#include "map.h"
#include "entity.h"
#include "skill/skill.h"
#include "move.h"

using json = nlohmann::json;

void AIState::Destroy()
{
    mGc = nullptr;
}

void AIState::Enter()
{
}

void AIState::Exit()
{
}

void AIState::UpdateSkillQueue(Npc* npc)
{
}

void AIState::NavigateQueue(Npc *npc, Map* map, int targetTileId, float offsetDis)
{
    using namespace std;
    namespace mh = MapHelper;
    namespace mvh = MoveHelper;
    string message {""};

    Skill* moveskill = SkillHelper::GetMovementSkill(npc);
    if (!moveskill) {
        message = "[INFO] " + npc->mName + "couldn't navigate to" + to_string(targetTileId);
        SDL_Log(message.c_str());
        SDL_Log("why: no movement skill");
        return;
    }
    
    //npc와 타겟 사이의 직선거리 타일들을 구함

    //TODO: npc의 이동력만 볼게 아니라 지형도 봐야한다.
    int apPerTile = StatHelper::GetApPerTileMove(npc);

    //DEBUGGING
    //액터를 기준으로 타겟의 방향을 산출하고 방향을 기준으로 다음 타일 아이디를 구한다.
    
    //예약을 초기화하고 시뮬레이션으로 경로를 설정한 뒤 최종 목적지의 타일은 예약 상태로 변경한다.

    map->mMapTiles[npc->mReservedTid]->mIsReserved = false; //이전 타일 예약 초기화

    Log::LogInfo("Navigate queue: tile unreserved, tile id:" + std::to_string(npc->mReservedTid), System::sLogOptionAIOn);
    
    //한칸씩 시뮬레이션 돌린다
    std::vector<int> tids; //스킬 컨텍스트에 전달하기 위한 타일 아이디 컨테이너다.

    int currentTID = npc->mTileId; //캐싱용 tid
    int nextTID = npc->mTileId; //초기 값

    while (true) {        
        nextTID = AIMoveHelper::GetNextTID(mGc, map, currentTID, targetTileId, offsetDis); //이전 tid값을 계승하여 다음 tid값을 계산한다.
        
        if (tids.empty()) {
            //컨테이너가 비었을 경우 정상 작동한다.
            int apcost = mvh::GetMoveCost(currentTID, nextTID, apPerTile, map);
            if (mVirtualAp < apcost) {
                //엔티티 ap 유효성 검사
                SDL_Log("Ap insufficient");
                break;
            }
            tids.push_back(nextTID); 
            Log::LogVerbose("Next TID pushed: " + std::to_string(nextTID), System::sLogOptionAIOn);
            mVirtualAp -= apcost;
            currentTID = nextTID; //동작 완료후 tid를 계승
        }

        else if (tids.back() != nextTID) {
            //컨테이너의 back이 중복되지 않은 tid일 경우 정상 작동한다.
            int apCost = mvh::GetMoveCost(currentTID, nextTID, apPerTile, map);
            if (mVirtualAp < apCost) {
                Log::LogVerbose("Ap insufficient", System::sLogOptionAIOn);
                break;
            }
            tids.push_back(nextTID); 
            Log::LogVerbose("Next TID pushed: " + std::to_string(nextTID), System::sLogOptionAIOn);
            mVirtualAp -= apCost;
            currentTID = nextTID; //동작 완료후 tid를 계승
        }
        else if (tids.back() == nextTID) {
            //중복되었을 경우 tid 컨테이너에 푸시하지 않고 탈출한다.
            Log::LogVerbose("TID duplicate, not pushing", System::sLogOptionAIOn);
            break;
        }
    }

    map->mMapTiles[currentTID]->mIsReserved = true; //최신 목적지 타일 예약
    npc->mReservedTid = currentTID; //npc의 예약 타일 아이디 캐싱
    Log::LogInfo("Navigate skill queue: tile reserved, tile id: " + std::to_string(currentTID), System::sLogOptionAIOn);

    //스킬 큐에 푸시하는 단계
    SkillContext* skctx = new SkillContext(moveskill, npc, tids, map);
    npc->mSkillCtxQueue.push(skctx);
    Log::LogVerbose("Navigate queued", System::sLogOptionAIOn);
}

bool AIState::AffectTargetQueue(Npc *actor, Skill* skill, Entity *target, Map *map)
{
    Math mth;
    namespace mh = MapHelper;
    namespace mvh = MoveHelper;
    namespace skh = SkillHelper;
    
    json skd = skh::GetSkillData(mGc, skill->mCode);
    bool isValid = ApplySkillCost(skill, actor);
    if (!isValid) return false;

    SkillContext* skctx = new SkillContext(skill, actor, target, map);
    actor->mSkillCtxQueue.push(skctx);
    Log::LogVerbose("attack skill queued", System::sLogOptionAIOn);

    return true;
}

bool AIState::ApplySkillCost(Skill *skill, Entity* ent)
{
    namespace skh = SkillHelper;
    json skd = skh::GetSkillData(mGc, skill->mCode);

    int apuse = skh::GetApUse(skd, skill, ent);
    int spuse = skh::GetSpUse(skd, skill, ent);
    int hpuse = skh::GetHpUse(skd, skill, ent);

    if (mVirtualAp >= apuse && mVirtualHp >= hpuse && mVirtualSp >= spuse) {
        mVirtualAp -= apuse;
        mVirtualSp -= spuse;
        mVirtualHp -= hpuse;
        return true;
    }
    else return false; //자원 소모시 음수가 된다면 거짓을 반환해준다.
}

IdleState::IdleState(GameContext *gc)
{
    mGc = gc;
}

IdleState::~IdleState()
{
    Destroy();
}

void IdleState::Destroy()
{
    mGc = nullptr;
}

void IdleState::UpdateSkillQueue(Npc* npc)
{
    SDL_Log("ai idle state: update skill queue");
    
    //이동 스킬이 없다면
    Skill* currentSkill = SkillHelper::GetMovementSkill(npc);
    if (!currentSkill) return;

    //이동 스킬이 있다면
    //이미 스킬 큐에 무언가 있다면 반환
    if (!npc->mSkillCtxQueue.empty()) return;

    int num = Random::IDistribution(0, 8);
    //정지
    if (num == 0) return;

    std::vector<int> tileIds;
    Map* currentMap = mGc->mMapm->mCurrentMap;
    namespace mh = MapHelper;
    Point p = {0, 0};

    using namespace std;
    std::string message {""};
    if (mPrevTileId == -1) {
        tileIds.push_back(npc->mTileId);
        message = "update skill queue: npc moving from tile id: " + to_string(npc->mTileId);
        p = mh::GetPosPoint(npc->mTileId, currentMap);    
    }
    else {
        tileIds.push_back(mPrevTileId);
        message = "update skill queue: npc moving from tile id: " + to_string(mPrevTileId);
        p = mh::GetPosPoint(mPrevTileId, currentMap);
    }
    SDL_Log(message.c_str());

    if (num == 1) p.mX -= 1; p.mY -= 1;  
    if (num == 2) p.mY -= 1;
    if (num == 3) p.mX += 1; p.mY -= 1;
    if (num == 4) p.mX += 1;
    if (num == 5) p.mX += 1; p.mY += 1;
    if (num == 6) p.mY += 1;
    if (num == 7) p.mX -= 1; p.mY += 1;
    if (num == 8) p.mX -= 1;

    int targetTid = mh::WhatTileOnPoint(p, currentMap);
    message = "update skill queue: npc moving to tile id: " + to_string(targetTid);
    SDL_Log(message.c_str());

    mPrevTileId = targetTid;
    tileIds.push_back(targetTid);

    json& skillTable = mGc->mSkm->mSkillDb["items"];
    json sd = skillTable[currentSkill->mCode];

    SkillContext* skctx = new SkillContext(currentSkill, tileIds, currentMap);
    npc->mSkillCtxQueue.push(skctx);
}

CombatState::CombatState(GameContext *gc)
{
    mGc = gc;
}

CombatState::~CombatState()
{
    Destroy();
}

void CombatState::Destroy()
{
    mGc = nullptr;
}

void CombatState::UpdateSkillQueue(Npc* npc)
{
    SDL_Log("update skill queue: combat");
    json aidata = AIHelper::GetAIData(mGc, npc);
    //세 가중치는 합쳐서 1이 되어야 한다.
    //이정도로 ai 한테 자유도를 줄지는 고려해야한다.
    // float atkw = aidata["attack_weight"].get<float>();
    // float defw = aidata["defense_weight"].get<float>();
    // float movw = aidata["move_weight"].get<float>();

    Map* map = mGc->mMapm->mCurrentMap;
    if (map->mPawns.empty()) return;
    
    //TODO: 표적을 나름대로 찾아서 공격하게 만들자.
    Entity* p = map->mPawns[0];
    
    npc->ClearSkCtxQueue();

    //TODO: 현재는 근접전만을 상정해서 스킬 큐를 업데이트 한다.
    //TODO: 싱글 타겟 스킬만 랜덤으로 골라서 공격하게 해놓았다.

    MeleeQueue(map, npc, p);
}

void CombatState::MeleeQueue(Map *map, Npc *actor, Entity *target)
{
    namespace skh = SkillHelper;

    Skill* skill = actor->GetRandomSkill(mGc, "single_target");
    json skd = skh::GetSkillData(mGc, skill->mCode);
    float skrange = skh::GetSkillRange(skd, skill);

    NavigateQueue(actor, map, target->mTileId, skrange);

    //예약된 타일과 타겟 타일 사이의 거리를 구해 실제로 스킬을 쓸수 있는지를 확인한다.
    float curDis = MapHelper::GetDistanceBetween(map, actor->mReservedTid, target->mTileId);

    if (curDis > skrange) return; //실제 거리가 사정거리보다 크면 반환한다.

    //여력이 된다면 계속 공격한다.
    bool keepDoing {true}; 
    while(keepDoing) {
        keepDoing = AffectTargetQueue(actor, skill, target, map);
    }
}

FleeState::FleeState(GameContext *gc)
{
    mGc = gc;
}

FleeState::~FleeState()
{
    Destroy();
}

void FleeState::Destroy()
{
    mGc = nullptr;
}

void FleeState::UpdateSkillQueue(Npc* npc)
{
}

AI::AI(GameContext* gc)
{
    mGc = gc;
    
    mIdleState = new IdleState(gc);
    mCombatState = new CombatState(gc);
    mFleeState = new FleeState(gc);

    mCurrentState = mIdleState;
}

AI::~AI()
{
    Destroy();
}

void AI::Destroy()
{
    delete mIdleState;
    delete mCombatState;
    delete mFleeState;
    mGc = nullptr;
}

void AI::Transition(GameContext* gctx, Npc* npc)
{
    json aidata = AIHelper::GetAIData(gctx, npc);
    
    float fleeHpMod = aidata["flee_hp"].get<float>();
    if (npc->mCurHp < StatHelper::GetMaxHp(npc) * fleeHpMod) {
        mCurrentState = mFleeState;
    }

    if (npc->mDemeanor == Demeanor::Hostile) {
        mCurrentState = mCombatState;
    }

    else {
        mCurrentState = mIdleState;
    }
}

void AI:: TakeTurn(GameContext* gctx, Npc* npc)
{
    SDL_Log("ai taketurn");

    gctx->mObjm->mUpdateInQueue = true;
    while (!npc->mSkillCtxQueue.empty()) {
        gctx->mObjm->mSkCtxUpdateQueue.push(npc->mSkillCtxQueue.front());

        npc->mSkillCtxQueue.pop();
    }

    mCurrentState->mPrevTileId = -1;
}

void AI::UpdateSkillQueue(GameContext* gctx, Npc* npc)
{
    Transition(gctx, npc);

    mCurrentState->mVirtualHp = npc->mCurHp; //계산을 위해 별도로 캐싱해준다.
    mCurrentState->mVirtualSp = npc->mCurSp; 
    mCurrentState->mVirtualAp = npc->mCurAp; 

    mCurrentState->UpdateSkillQueue(npc);
}

json AIHelper::GetAIData(GameContext *gctx, Entity *ent)
{
    json& entdata = gctx->mObjm->mJsm->mEntDb["items"][ent->mCode];
    //종족 필드의 문자열 데이터를 기반으로 ai를 결정한다.
    std::string kin = entdata["kin"].get<std::string>();

    json& aidata = gctx->mObjm->mEntm->mAim->mAIDb["items"][kin];
    return aidata;
}

int AIHelper::GetThreatValue(Entity *ent)
{
    int stat = 0;
    stat += ent->mStr;
    stat += ent->mEnd;
    stat += ent->mDex;
    stat += ent->mPer;
    stat += ent->mAgi;
    stat += ent->mWil;
    stat += ent->mInt;
    stat += ent->mSpd;

    return stat;
}

AIManager::AIManager()
{
    JsonHelper::LoadJsonFile(mAIDb, "data/ai/ai.json");
}

int AIMoveHelper::GetNextTID(GameContext *gctx, Map *map, int actorTID, int targetTID, float offsetDis)
{
    //offsetDis = 얼마나 떨어져 있어도 ok인지를 정함.
    if (offsetDis < 1.5f) {
        SDL_Log("[WARN] Get net TID: offsetDis less than 1.5, not intended for current version");
    }

    Vector2 vec = GetVectorFromTID(map, actorTID, targetTID);
    Log::LogInfo("Get final melee TID: vector2: " + std::to_string(vec.x) + ", " + std::to_string(vec.y), System::sLogOptionAIOn);
    Log::LogVerbose("Actor tile ID: " + std::to_string(actorTID), System::sLogOptionAIOn);

    int dirChecksum {0}; //체크섬용 방향 배열
    Direction dir = Math().GetDirection8(vec.x, vec.y); //초기 방향을 구한다.
    Direction8 dir8 = Direction8(dir); //초기 방향 객체를 생성한다.

    //경로 우회시 어떤 방향으로 차순위 경로를 탐색할지
    bool isCW = Random::BDistribution(0.5);

    //타겟과의 거리를 계산한다.
    float curDis = MapHelper::GetDistanceBetween(map, actorTID, targetTID);

    //체크섬을 기반으로 이동 가능 방향을 하나씩 소거한다.
    while (dirChecksum < 8) {
        
        //이미 근접해 있다면 굳이 연산하지 않는다.
        if (curDis <= offsetDis) {
            Log::LogVerbose("Target already adjacent", System::sLogOptionAIOn);
            return actorTID;
        }
    
        //액터와 타겟 사이의 벡터를 구해 진행 방향을 결정한다.

        //현재 방향을 기준으로 타일을 구하고 이동 가능 여부를 확인
        int nextTID = MapHelper::GetAdjacentTID(map, dir8.mDir, actorTID);

        if (map->mMapTiles[nextTID]->IsPassable()) {
            //이동 가능할 경우
            Log::LogVerbose("Passable", System::sLogOptionAIOn);
            return nextTID;
        }
        else {
            //이동이 불가할 경우
            Log::LogVerbose("Not passable", System::sLogOptionAIOn);
            Log::LogVerbose("Current direction" + std::to_string((int) dir8.mDir), System::sLogOptionAIOn);
            dirChecksum += 1;

            if (isCW) {
                dir8.GoCW();
                Log::LogVerbose("Direction set to clockwise, direction: " + std::to_string((int) dir8.mDir), System::sLogOptionAIOn);
            }
            else {
                dir8.GoCCW();
                Log::LogVerbose("Direction set to counter clockwise, direction: " + std::to_string((int) dir8.mDir), System::sLogOptionAIOn);
            } 

        } 
    }

    //반복문을 다 돌았을 경우 이동할 수 없었다는 뜻이므로 액터가 서있는 타일 아이디를 반환한다.
    Log::LogVerbose("No passable tile nearby", System::sLogOptionAIOn);
    return actorTID;
}

Vector2 AIMoveHelper::GetVectorFromTID(Map *map, int actorTID, int targetTID)
{
    Point p1 = MapHelper::GetPosPoint(actorTID, map);
    Point p2 = MapHelper::GetPosPoint(targetTID, map);

    int xdiff = p2.mX - p1.mX;
    int ydiff = p2.mY - p1.mY;

    return Vector2{xdiff, ydiff};
}
