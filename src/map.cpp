#include "pch.h"

#include "render.h"

#include "game_context.h"
#include "object_manager.h"
#include "game_event.h"
#include "turn.h"
#include "map.h"
#include "ui.h"
#include "math.h"
#include "camera.h"
#include "text.h"
#include "texture.h"
#include "system/system.h"
#include "scenario.h"
 #include "square.h"
#include "entity.h"
#include "skill/skill.h"
#include "move.h"
#include "team.h"

Grid::Grid(int x, int y, int offsetX, int offsetY, int xTiles, int yTiles, int tileLen, GridType gt)
{
    mGridType = gt;
    mTileLen = tileLen;
    mXTiles = xTiles; mYTiles = yTiles;

    mW = mTileLen*mXTiles;
    mH = mTileLen*mYTiles;

    mX = x; mY = y;
    mOffsetX = offsetX; mOffsetY = offsetY;
    mInitX = x; mInitY = y;

    mCam = new Camera(0, 0, 0);
}

void Grid::RenderTiles()
{
    Texture t;
    t.LoadFromFile("images/ui/frame.png");
    SDL_SetTextureScaleMode(t.mTexture, SDL_SCALEMODE_NEAREST);

    for (int i = 0; i < mYTiles; i++) {
        for (int j = 0; j < mXTiles; j++) {
            t.Render((float) mOffsetX + j*mTileLen,(float) mOffsetY + i*mTileLen, nullptr,(float) mTileLen,(float) mTileLen);
        }
    }
}

Map::~Map()
{
}

Map::Map(GameContext *gctx, int x, int y, int offsetX, int offsetY, int xTiles, int yTiles, int tileLen, MapType maptype)
{
    mGctx = gctx;
    mGridType = GridType::Map;
    mMapType = maptype;
    mTileLen = tileLen;
    mXTiles = xTiles; mYTiles = yTiles;

    mW = mTileLen*mXTiles;
    mH = mTileLen*mYTiles;

    mX = x; mY = y;
    mOffsetX = offsetX; mOffsetY = offsetY;
    mInitX = x; mInitY = y;

    mCam = new Camera(10, System::sWindowWidth + 4000, System::sWindowHeight + 4000);

    TextureManager tm;
    mTempTex = tm.CreateTempTexture(
        System::sRenderer,
        System::sWindowWidth + 4000, System::sWindowHeight + 4000
    );
}

void Map::Destroy()
{
    if (mTempTex != nullptr) {
        SDL_DestroyTexture(mTempTex);
        mTempTex = nullptr;
    }

    for (MapTile* tile : mMapTiles) {
        tile->Destroy();
        tile = nullptr;
    }

    mMapTiles.clear();
    mCurrentTurn = 0;

    delete this;
}

void Map::HandleEvent(SDL_Event &e, GameContext& gc, float mouseX, float mouseY)
{
    if(gc.mUim->mDialogueUI->mIsRender) return; //대화창이 렌더링중이면 반환한다.
    if(!mCanHandleEvent) return;

    //마우스오버
    //맵 이벤트 핸들러는 맵상에서의 범위 표시 등을 제어한다.
    //엔티티 자체의 포커스 여부 등은 제어하지 않는다.

    mouseX += mCam->mSight.x; //카메라 보정
    mouseY += mCam->mSight.y;

    Math mth;
    bool isInMap = mth.IsPointInSquare(mouseX, mouseY, mOffsetX, mOffsetY, mW, mH); 
    if (!isInMap) { //맵 밖에 있는 경우
        gc.mUim->mTileHLUI->mIsRenderBetweenTiles = false; //타일 ui 렌더링 플래그 거짓
        return;
    }

    int tid = MapHelper::GetTIdByFloatXY(mouseX, mouseY, this);
    MapTile* tile = mMapTiles[tid];

    //턴을 잡은 엔티티가 있을 경우 타겟을 금마로 설정
    Entity* target = gc.mTurnm->mCurrentTarget;
    if (!target) return; //턴을 잡은 엔티티가 없으면 반환

    //아군 엔티티 이동 동작 
    //타겟이 포커스 상태고 아군일때 이동 타일 범위 렌더링
    if (target != gc.mObjm->mEntm->mFocusedEnt || !target->mIsPawn) {
        //둘중 하나라도 만족하지 않으면 렌더링 안함
        gc.mUim->mTileHLUI->mIsRenderBetweenTiles = false;
        return;
    }
    else {
        gc.mUim->mTileHLUI->mIsRenderBetweenTiles = true;
    }

    //타일 범위 구하는 로직
    //두 타일 사이의 아이디가 담긴 컨테이너를 구한다.
    MapTile* tile1 = mMapTiles[target->mTileId];
    MapTile* tile2 = tile;
    std::vector<int> tids = MapHelper::GetTilesIdBetween(this, tile1, tile2);
    
    //타일 ui 관련 세팅
    if (gc.mSkm->mIsSkillReady) { //스킬매니저가 스킬을 사용할 준비가 되었다면
        //범위에 따라 타일을 제한한다.
        //현재는 광역공격을 위한 계산식은 없다.
        int range = SkillHelper::GetSkillRange(gc.mSkm->mSkillData, gc.mSkm->mSkill);
        
        if (range + 1 > tids.size()) {            
            //강조될 타일 개수보다 스킬 범위가 크면 타일 컨테이너를 조정하지 않는다.
        } 
        else {
            //스킬 범위가 타일 개수보다 적은 경우
            std::vector<int> tidsCpy = tids; //복사해놓는다.
            tids.clear(); //실제 사용할 객체를 비운다.
            for (int i = 0; i < range+1; i++) {
                tids.push_back(tidsCpy[i]); //복사된 친구에게서 다시 원소를 받는다. 범위만큼만.
            }
        }

        gc.mUim->mTileHLUI->SetTileIds(tids);
        //마우스 왼쪽 클릭하고 놓았을 때
        if (!System::sIsLeftMouseClicked || e.type != SDL_EVENT_MOUSE_BUTTON_UP) return;

        //기술 발현데스
        gc.mSkm->mMap = this; //이 단계에서 스킬 발동에 필수적인 멤버 변수들이 모두 설정된다.
        gc.mSkm->SetTileIds(tids);
        gc.mSkm->ActivateSkill();
    }
}

void Map::GenerateMapTiles()
{
    int id = 0;

    for (int i = 0; i < mYTiles; i++) {
        for (int j = 0; j < mXTiles; j++) {
            MapTile* tile = new MapTile(mOffsetX + j*mTileLen, mOffsetY + i*mTileLen, mTileLen, mTileLen);
            tile->mId = id;

            mMapTiles.push_back(tile);
            mMapTileMap[Vector2 {j, i}] = tile;

            id++;
        }
    }
}

void Map::GenerateCityTiles()
{
    int id = 0;
    std::string path = "images/facility/frame.png";

    for (int i = 0; i < mYTiles; i++) {
        for (int j = 0; j < mXTiles; j++) {
            MapTile* tile = new MapTile(mOffsetX + j*mTileLen, mOffsetY + i*mTileLen, mTileLen, mTileLen, path);
            tile->mId = id;

            mMapTiles.push_back(tile);

            id++;
        }
    }
}

void Map::RenderOnUpdate()
{
    if (mIsMapUpdate == false) {
        SDL_RenderTexture(System::sRenderer, mTempTex, &mCam->mSight, nullptr);
        return;
    }

    SDL_Log("updating Map on update flag");
    SDL_SetRenderTarget(System::sRenderer, mTempTex); //렌더러 타겟으로 설정
    SDL_SetRenderDrawColor(System::sRenderer, 0x00, 0x00, 0x00, 0x00);
    SDL_SetTextureBlendMode(mTempTex, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
    SDL_RenderClear(System::sRenderer);

    for (MapTile* tile : mMapTiles) {
        tile->mTileTex->Render(
            tile->mX, tile->mY, nullptr,
            static_cast<float>(mTileLen), static_cast<float>(mTileLen) 
        );
    }

    //렌더러 타겟 해제
    SDL_SetRenderTarget(System::sRenderer, NULL);
    //렌더링 완료하면 플래그 변수 초기화
    mIsMapUpdate = false;
}

void Map::RenderEntities()
{

}

MapTile::MapTile(int x, int y, int w, int h, std::string path)
{
    mX = x; mY = y;
    mW = w; mH = h;

    //비트 필드 초기화
    mIsEntOn = false;
    mIsReserved = false;

    mTileTex = new Texture();

    if (mTileTex->LoadFromFile(path) == false) {
        std::string message = path + " not loaded";
        SDL_Log(message.c_str());
    }
    SDL_SetTextureBlendMode(mTileTex->mTexture, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
    SDL_SetTextureScaleMode(mTileTex->mTexture, SDL_SCALEMODE_NEAREST);
}

void MapTile::Destroy()
{
    if (mTileTex != nullptr) {
        mTileTex->Destroy();
    }

    delete this;
}

void MapTile::ActivateMoveEv()
{
    if (mMapEv) mMapEv->Trigger();
}

void MapTile::HandleEvent(SDL_Event &e, GameContext &gc, float mouseX, float mouseY)
{
    if (!System::sIsLeftMouseClicked || e.type != SDL_EVENT_MOUSE_BUTTON_UP) return;
    //클릭 후 버튼 업 감지

    TeamManager* tm = gc.mObjm->mTeamm;
    PawnTeam* pt = tm->GetPawnTeamByTId(mId);
    Team* t = tm->GetNpcTeamByTId(mId);

    Team* targetTeam {nullptr};
    if (pt) {
        targetTeam = pt;
    }
    else if (t) {
        targetTeam = t;
    }

    if (targetTeam) {
        tm->FocusTeam(targetTeam);
    }

    
}

void MapTile::ChangeTexture(std::string path)
{
    if (mTileTex->LoadFromFile(path) == false) {
        SDL_Log(SDL_GetError());
    }
}

bool MapTile::IsPassable()
{
    if (mIsReserved) return false;
    if (mIsEntOn) return false;

    else return true;
}

int MapHelper::GetTIdByFloatXY(float x, float y, Grid *grid)
{
    float xDis = x - static_cast<float>(grid->mOffsetX + grid->mX);
    float yDis = y - static_cast<float>(grid->mOffsetY + grid->mY);
    int xPos = xDis/grid->mTileLen; //상대 거리를 타일 크기로 나누어 타일 좌표를 구한다.
    int yPos = yDis/grid->mTileLen;

    //좌표에 한계를 지정한다.
    if (xPos >= grid->mXTiles) xPos = grid->mXTiles - 1;
    if (yPos >= grid->mYTiles) yPos = grid->mYTiles - 1;
    if (xPos < 0) xPos = 0;
    if (yPos < 0) yPos = 0;

    //맵 아이디를 구한다.
    int id = xPos + (grid->mXTiles * yPos);
    return id;
}

int MapHelper::GetTIdByTileXY(Vector2 xy, Grid *grid)
{
    int x = xy.x; int y = xy.y;

    if (x >= grid->mXTiles) x = grid->mXTiles - 1;
    if (y >= grid->mYTiles) y = grid->mYTiles - 1;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    
    int id = x + (grid->mXTiles * y);

    return id;    
}

int MapHelper::GetOffsetTileId(int tileId, Grid *grid, int xdis, int ydis)
{
    Vector2 self = GetTileXY(tileId, grid);
    Vector2 target = {self.x + xdis, self.y + ydis};

    return GetTIdByTileXY(target, grid);
}

std::set<int> MapHelper::GetNearestTileIds(int centerTid, Map* map, unsigned int levelParam)
{
    using namespace std;
    std::set<int> res;

    int level = static_cast<int> (levelParam);

    if (level == 0) {
        SDL_Log("[ERROR] get neareast tile ids: level cannot be 0!");
        return res;
    }

    SDL_Log("getting nearest tile ids, center id : %d", centerTid);

    for (int xdis = -level; xdis <= level; xdis += level) {
        for (int ydis = -level; ydis <= level; ydis += level) {
            if (xdis == 0 && ydis == 0) continue;
            int id = GetOffsetTileId(centerTid, map, xdis, ydis);
            SDL_Log("%d, x: %d, y: %d", id, xdis, ydis);
            res.insert(id);
        }
    }

    int gap = level - 1;
    if (gap > 0) {
        //let us debug
    }

    return res;
}

// 미완성임
int MapHelper::GetClosestTileId(Map *map, int selfTid, std::set<int> &candidateTileIds)
{
    std::set<int> res;
    std::vector<int> tempTids;

    for (int tid : candidateTileIds) {
        std::vector<int> tids = GetTilesIdBetween(map, selfTid, tid);
        int apCost = MoveHelper::GetApCost(tids, map, 50);
        res.insert(apCost);
    }

    int min = *res.begin();

    return min;
}

std::vector<int> MapHelper::GetTilesIdBetween(Map *map, MapTile *tile1, MapTile *tile2)
{
    std::vector<int> ret;

    int tileLen = map->mTileLen;
    int x1 = (tile1->mX - map->mOffsetX) / tileLen;
    int y1 = (tile1->mY - map->mOffsetY) / tileLen;
    int x2 = (tile2->mX - map->mOffsetX) / tileLen;
    int y2 = (tile2->mY - map->mOffsetY) / tileLen;

    //여기서 브레젠험 알고리즘을 사용한다.
    int dx = std::abs(x2 - x1);
    int dy = -std::abs(y2 - y1);
    int sx = x1 < x2 ? 1 : -1; 
    int sy = y1 < y2 ? 1 : -1;

    int err = dx + dy; int e2; //오차.

    while (true) {
        int id = GetTIdByFloatXY(x1 * tileLen + map->mOffsetX, y1 * tileLen + map->mOffsetY, map);
        ret.push_back(id);

        e2 = 2*err;
        if (e2 >= dy) {
            if (x1 == x2) break;
            err += dy;
            x1 += sx;
        }
        if (e2 <= dx) {
            if (y1 == y2) break;
            err += dx;
            y1 += sy;
        }
    }
    return ret;
}

std::vector<int> MapHelper::GetTilesIdBetween(Map *map, int tileId1, int tileId2)
{
    using namespace std;
    MapTile* tile1 = map->mMapTiles[tileId1];
    MapTile* tile2 = map->mMapTiles[tileId2];

    return GetTilesIdBetween(map, tile1, tile2);
}

std::unordered_map<std::string, int> MapHelper::PosXYByTileId(int id, Grid *grid)
{
    int posY = id / grid->mXTiles;
    int posX = id - posY * grid->mXTiles;

    std::unordered_map<std::string, int> ret;
    ret.insert({"x", posX});
    ret.insert({"y", posY});

    return ret;
}

Vector2 MapHelper::GetTileXY(int tileId, Grid *grid)
{
    int posY = tileId / grid->mXTiles;
    int posX = tileId - posY * grid->mXTiles;

    Vector2 xy = {posX, posY};
    return xy;
}

float MapHelper::GetDistanceBetween(Map *map, int TID1, int TID2)
{
    std::vector<int> TIDs = GetTilesIdBetween(map, TID1, TID2);
    int diamoves = MoveHelper::GetDiagonalMoves(TIDs, map);

    int smoves = (int) TIDs.size() - diamoves - 1;
    float targetDis = diamoves * 1.5 + smoves;

    return targetDis;
}

//예외 상황시 -1을 반환함.
int MapHelper::GetAdjacentTID(Map *map, Direction dir, int initTID)
{
    if (dir == Direction::East) {
        Vector2 p = GetTileXY(initTID, map);
        return GetTIdByTileXY(Vector2 {p.x + 1, p.y}, map);
    }
    if (dir == Direction::West) {
        Vector2 p = GetTileXY(initTID, map);
        return GetTIdByTileXY(Vector2 {p.x - 1, p.y}, map);
    }
    if (dir == Direction::North) {
        Vector2 p = GetTileXY(initTID, map);
        return GetTIdByTileXY(Vector2 {p.x, p.y - 1}, map);
    }
    if (dir == Direction::South) {
        Vector2 p = GetTileXY(initTID, map);
        return GetTIdByTileXY(Vector2 {p.x, p.y + 1}, map);
    }
    if (dir == Direction::NE) {
        Vector2 p = GetTileXY(initTID, map);
        return GetTIdByTileXY(Vector2 {p.x + 1, p.y - 1}, map);
    }
    if (dir == Direction::NW) {
        Vector2 p = GetTileXY(initTID, map);
        return GetTIdByTileXY(Vector2 {p.x - 1, p.y - 1}, map);
    }
    if (dir == Direction::SE) {
        Vector2 p = GetTileXY(initTID, map);
        return GetTIdByTileXY(Vector2 {p.x + 1, p.y + 1}, map);
    }
    if (dir == Direction::SW) {
        Vector2 p = GetTileXY(initTID, map);
        return GetTIdByTileXY(Vector2 {p.x - 1, p.y + 1}, map);
    }
    if (dir == Direction::None) {
        SDL_Log("[INFO] GetAdjacentTID: direction none");
        Vector2 p = GetTileXY(initTID, map);
        return initTID;
    }

    else {
        SDL_Log("[ERROR] Get adjacent TID");
        return -1;
    }
}

MapManager::MapManager(GameContext* gctx)
{
    //오버맵에 도시 생성
    mOverMap = new Overmap(gctx, 0, 0, System::sWindowWidth*0.5 - 6 * 40 , 100, 6 ,6, 80, MapType::OverMap); //월드 맵 객체 생성
    
    int cityIdx = mOverMap->mXTiles * mOverMap->mYTiles * 0.5 - mOverMap->mXTiles * 0.5;

    SDL_Color tc = {0xE0, 0xE0, 0xE0, 0xFF};

    mSubMap = new Submap(gctx, 0, 0, System::sWindowWidth*0.5 - 6*40, 100, 16, 16, 80, MapType::SubMap); //서브맵 객체 생성

    mCityMap = new Map(gctx, 0, 0, System::sWindowWidth*0.5 - 6*40, 100, 32, 32, 80, MapType::CityMap);
    mCityMap->GenerateCityTiles();
}

Submap::Submap(GameContext* gctx, int x, int y, int offsetX, int offsetY, int xTiles, int yTiles, int tileLen, MapType mt) :
Map (gctx, x, y, offsetX, offsetY, xTiles, yTiles, tileLen, mt)
{
    GenerateMapTiles();
    SetDefaultMapEvs(gctx);
}

void Submap::SetDefaultMapEvs(GameContext* gctx)
{
    //TODO: 이동함수를 이벤트객체에 전달해주기
    for (int i = 0; i < mXTiles; i++) {
        if (!mMapTileMap[Vector2 {i, 0}]) 
        mMapTileMap[Vector2 {i, 0}]->mMapEv = new MapEvent(gctx, new GameEventContext(EventTarget::Submap, EventDetail::PawnsReturnToOvermap));
        mMapTileMap[Vector2 {i, mYTiles-1}]->mMapEv = new MapEvent(gctx, new GameEventContext(EventTarget::Submap, EventDetail::PawnsReturnToOvermap));
    }
    for (int i = 0; i < mYTiles; i++) {
        mMapTileMap[Vector2 {0, i}]->mMapEv = new MapEvent(gctx, new GameEventContext(EventTarget::Submap, EventDetail::PawnsReturnToOvermap));
        mMapTileMap[Vector2 {mXTiles-1, i}]->mMapEv = new MapEvent(gctx, new GameEventContext(EventTarget::Submap, EventDetail::PawnsReturnToOvermap));
    }
}

void Submap::Update()
{
    if (!mConds.empty()) UpdateCond(); //조건 객체가 존재하는 경우 컨디션을 업데이트한다.
}

//PS: 프레임마다 체크하는데 최적화할 여지가 있긴함. 우선순위는 떨어짐.
void Submap::UpdateCond()
{
    
}

void Submap::CompleteCond(int idx)
{
    if (mConds.empty()) {
        SDL_Log("[WARN] Complete Condition: condition container is empty!");
        return;
    }

    Condition* cond = mConds[idx];
    if (!cond) {
        SDL_Log("[WARN] Complete Condition: condition is null!!!");
        return;
    }

    cond->Complete();
    mConds.erase(mConds.begin()+idx);

    delete cond;
    cond = nullptr;
    SDL_Log("[INFO] Completed condition");
}

bool Submap::HandleGameEvent(GameEventContext* gectx)
{
    if (!gectx) return false;

    using ed = EventDetail;

    //적이 모두 사망했음
    if (gectx->mDetail == ed::EnemiesDead) {
        int i = 0;
        for (Condition* cond : mConds) {
            if (cond->mCondType == "dead" && cond->DoesContainDetail("all_enemies")) {
                CompleteCond(i);
                return true;
            }
            i++;
        }
    }
    //아군이 오버맵으로 귀환한다.
    else if (gectx->mDetail == ed::PawnsReturnToOvermap) {
        //맵에 있는 제약조건을 검사한다.
        for (Condition* cond : mConds) {
            for (CondRestriction cr : cond->mRestricts) {
                if (cr == CondRestriction::CannotEscape) {
                    //도망못가
                    SDL_Log("[INFO] Submap Eventandler: cannot escape");
                    return true;
                }
            }
        }

        Map* map {nullptr};
        if (gectx->mTarget == EventTarget::Submap) map = mGctx->mMapm->mSubMap;
        else if (gectx->mTarget == EventTarget::Citymap) map = mGctx->mMapm->mCityMap;
        else {
            SDL_Log("[WARN] Submap Eventhandler: No map selected!");
            map = mGctx->mMapm->mSubMap;
        } 

        for (Entity* ent : map->mPawns) {
            mGctx->mObjm->mEntm->DespawnEntity(*mGctx->mObjm, map, ent);
        }

        SDL_Log("[EVENT] Pawns returned to overmap team");
        return true;
    }

    return false;
}

Overmap::Overmap(GameContext* gctx, int x, int y, int offsetX, int offsetY, int xTiles, int yTiles, int tileLen, MapType mt) :
Map (gctx, x, y, offsetX, offsetY, xTiles, yTiles, tileLen, mt)
{
    GenerateMapTiles();
}

//WIP
bool Overmap::HandleGameEvent(GameEventContext *gectx)
{
    return false;
}

void Overmap::HandleEvent(SDL_Event &e, GameContext &gc, float mouseX, float mouseY)
{
    if (gc.mUim->mDialogueUI->mIsRender) return;
    if (!mCanHandleEvent) return;

    mouseX += mCam->mSight.x;
    mouseY += mCam->mSight.y;

    bool isMouseInMap = Math().IsPointInSquare(mouseX, mouseY, mOffsetX, mOffsetY, mW, mH);
    if (!isMouseInMap) {
        gc.mUim->mTileHLUI->mIsRenderBetweenTiles = false;
        return;
    }

    int tid = MapHelper::GetTIdByFloatXY(mouseX, mouseY, this);

    mMapTiles[tid]->HandleEvent(e, gc, mouseX, mouseY);
}
