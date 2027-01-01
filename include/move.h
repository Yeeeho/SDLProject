#pragma once

#include <queue>
#include "math.h"

class Npc;
struct GameContext;
class UIManager;
class ObjectManager;
class Entity;
class Map;
class MapTile;

class MoveManager {
    public:
    MoveManager(GameContext* gctx, UIManager* uim, ObjectManager* objm);

    GameContext* mGc {nullptr};
    UIManager* mUim {nullptr}; //해제하면 큰일난다.
    ObjectManager* mObjm {nullptr};

    void SetEntitySpeed(Entity* ent, int xspd, int yspd);

    void MoveEntity(Map* map, Entity* ent);
    void MoveEntityTo(Map* map, Entity* ent, Vector2 xy);
    void MoveEntityTo(Map* map, Entity* ent, int currentTileId, int targetTileId);
};

enum class MoveErrorCode {
    Success, NoAp, PreReserved, 
};

namespace MoveHelper {
    bool CheckDiagonalMove(int firstTileId, int lastTileId, Map* map);
    int GetMoveCost(int firstTID, int lastTID, int apPerTile, Map* map); //대각선 이동을 판별해서 ap코스트를 결정해준다.

    //대각선 이동을 순서대로 큐에 집어넣음
    std::queue<bool> GetDiagonalMoveQueue(std::vector<int> tids, Map* map);
    
    int GetDiagonalMoves(std::vector<int> tids, Map* map); //대각선 이동이 총 몇번 일어나는지만 구함

    //한칸 이동을 시뮬레이션해서 이동이 유효한지 아닌지 반환해주는 녀석
    MoveErrorCode CheckOneMove(GameContext *gctx, int firstTid, int adjacentTid, int apPerTile, Map *map);
    int GetMaxReachTid(GameContext *gctx, Npc* npc, std::vector<int> tids, int apPerTile, Map *map);

    int GetApCost(std::vector<int> tids, Map* map, int apPerTile);
};