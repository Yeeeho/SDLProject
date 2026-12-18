#include "pch.h"

#include "game_context.h"
#include "object_manager.h"
#include "item/item_manager.h"
#include "move.h"
#include "ui.h"
#include "map.h"
#include "entity.h"
#include "ai.h"

MoveManager::MoveManager(UIManager* uim, ObjectManager* objm)
{
    mUim = uim; mObjm = objm;
}

void MoveManager::SetEntitySpeed(Entity *ent, int xspd, int yspd)
{
    ent->mXspeed = xspd;
    ent->mYspeed = yspd;
}

void MoveManager::MoveEntity(Map* map, Entity* ent) {
    ent->mMapX += ent->mXspeed;
    ent->mXspeed = 0;

    ent->mMapY += ent->mYspeed;
    ent->mYspeed = 0;
}

//쓰지마라.
void MoveManager::MoveEntityTo(Map *map, Entity *ent, MapTile *tile1, MapTile *tile2)
{
    std::vector<int> ids;
    namespace mh = MapHelper;
    ids = mh::GetTilesIdBetween(map, tile1, tile2);
    if (ids.size() < 2) return; //제자리
 
    //T이 반복문 하자있다.
    for (int i = 0; i < ids.size(); i++) {
        std::unordered_map<std::string, int> xy1 = mh::PosXYByTileId(ids[i], map);
        std::unordered_map<std::string, int> xy2 = mh::PosXYByTileId(ids[i+1], map);
        int xDiff = xy2["x"] - xy1["x"];
        int yDiff = xy2["y"] - xy2["y"];

        if (xDiff != 0 && yDiff != 0) {
            //대각선 이동, 이걸 조건문으로 필터링하는 이유는 대각선일땐 이동력을 더 소모해야 하기 때문.
        }

        SetEntitySpeed(ent ,xDiff, yDiff);
        MoveEntity(map, ent);
    }
}

//개간단한 함수다.
void MoveManager::MoveEntityTo(Map *map, Entity *ent, int currentTId, int targetTId)
{
    MapTile* originTile = map->mMapTiles[currentTId];
    MapTile* targetTile = map->mMapTiles[targetTId];
    //좌표 변경
    ent->mMapX = targetTile->mX;
    ent->mMapY = targetTile->mY;

    //엔티티가 참조하는 타일 id 덮어쓰기
    ent->mTileId = targetTId;

    //구 타일의 정보 삭제후 신 타일에 정보 로드
    originTile->mIsEntOn = false;
    targetTile->mIsEntOn = true;
    //포커스 스프라이트 업데이트
    mUim->mFocusIcon->SetDimension(ent->mMapX, ent->mMapY, map->mTileLen, map->mTileLen);
    mObjm->mItm->mIsRenderUpdate = true;
    //툴팁도 업데이트
    mUim->mToolTip->mIsRenderUpdate = true;
    //타일 강조 ui의 참조 타일 컨테이너도 비움
    mUim->mTileHLUI->ClearTileIds();
}

bool MoveHelper::CheckDiagonalMove(int firstTileId, int lastTileId, Map* map)
{
    bool isDiagonal = false;

    namespace mh = MapHelper;
    std::unordered_map<std::string, int> xy1 = mh::PosXYByTileId(firstTileId, map);
    std::unordered_map<std::string, int> xy2 = mh::PosXYByTileId(lastTileId, map);
    int xDiff = xy2["x"] - xy1["x"];
    int yDiff = xy2["y"] - xy1["y"];

    // std::string message = std::to_string(xDiff) + "/" + std::to_string(yDiff);
    // SDL_Log(message.c_str());

    if (xDiff != 0 && yDiff != 0) {
        //대각선 이동, 이걸 조건문으로 필터링하는 이유는 대각선일땐 이동력을 더 소모해야 하기 때문.
        isDiagonal = true;
    }

    return isDiagonal;
}

int MoveHelper::GetMoveCost(int firstTID, int lastTID, int apPerTile, Map *map)
{
    bool isDia = CheckDiagonalMove(firstTID, lastTID, map);

    if (isDia) return (int) apPerTile * 1.5;
    else return apPerTile;
}

std::queue<bool> MoveHelper::GetDiagonalMoveQueue(std::vector<int> tids, Map *map)
{
    std::queue<bool> diaQueue;

    //타일 아이디 컨테이너의 크기를 확인한다.
    if ((int) tids.size() < 2) {
        SDL_Log("[WARN] Get Diagonal Move Queue: tile ids size should more than 1!");
        return diaQueue;
    }

    for (int i = 0; i < (int) tids.size()-1; i++) {
        bool isDiagonal = CheckDiagonalMove(i, i+1, map);
        diaQueue.push(isDiagonal);
    }

    return diaQueue;
}

int MoveHelper::GetDiagonalMoves(std::vector<int> tids, Map *map)
{
    bool check = false;
    int count = 0;
    for (int i = 0; i < tids.size() - 1; i++) {
        check = CheckDiagonalMove(tids[i], tids[i+1], map);
        if (check) count++;
    }

    return count;
}

MoveErrorCode MoveHelper::CheckOneMove(GameContext *gctx, int firstTid, int adjacentTid, int apPerTile, Map *map)
{
    MoveErrorCode merr;
    
    bool isDiaMove = MoveHelper::CheckDiagonalMove(firstTid, adjacentTid, map);
    AIState* curState = gctx->mObjm->mEntm->mEntAI->mCurrentState;

    if (map->mMapTiles[adjacentTid]->mIsReserved || map->mMapTiles[adjacentTid]->mIsEntOn) {
        return MoveErrorCode::PreReserved;
    }

    if (isDiaMove) {
        if (curState->mVirtualAp < apPerTile * 1.5) {
            return MoveErrorCode::NoAp;
        }
        curState->mVirtualAp -= apPerTile * 1.5;
    }
    else {
        if (curState->mVirtualAp < apPerTile) {
            return MoveErrorCode::NoAp;
        }
        curState->mVirtualAp -= apPerTile;
    }

    merr = MoveErrorCode::Success;
    return merr;
}

//이제안쓴다.
int MoveHelper::GetMaxReachTid(GameContext *gctx, Npc* npc, std::vector<int> tids, int apPerTile, Map *map)
{
    if ((int) tids.size() < 2) {
        SDL_Log("[INFO] Get max reach tild id: tile ids size less than 2");
        return npc->mTileId;
    }

    int finalTid = tids.back();
    for (int i = 0; i < (int) tids.size()-1; i++) {
        //이동이 성공하지 못하면 에러코드를 분석해서 다음 행동을 결정한다.
        MoveErrorCode merr = CheckOneMove(gctx, tids[i], tids[i+1], apPerTile, map);
        if (merr == MoveErrorCode::NoAp) {
            finalTid = tids[i];
            break;
        }

        if (merr == MoveErrorCode::PreReserved) {
            Point p1 = MapHelper::GetPosPoint(tids[i], map);
            Point p2 = MapHelper::GetPosPoint(tids.back(), map);
        }
    }

    return finalTid;
}

int MoveHelper::GetApCost(std::vector<int> tids, Map *map, int apPerTile)
{
    //대각선 이동 개수와 수직 이동 개수를 구한다.
    int diaMoves = GetDiagonalMoves(tids, map);
    int straightMoves = tids.size() - 1 - diaMoves;

    return apPerTile * straightMoves + apPerTile * diaMoves * 1.5;
}

