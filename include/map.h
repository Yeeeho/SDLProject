#pragma once

#include <vector>
#include <string>
#include <unordered_map>


#include "math.h"

//전방 선언
struct GameContext;
class GameEvent; class MapEvent;
class Item; struct ItemStack;
class GameStateManager;
class UIManager;
class ObjectManager;
class Camera;
class Entity;
class MapTile;
class Texture;
class UI;

enum class GridType {
    Default, Map, Inventory
};

class Grid {
    //맵의 상위 객체
    //그리드가 필요한 곳에 써야함
    public:
    Grid() = default;
    Grid(int x, int y, int offsetX, int offsetY, int xTiles, int yTiles, int tileLen, GridType gt);

    virtual void RenderTiles();
    
    Camera* mCam {nullptr}; //카메라

    GridType mGridType {GridType::Default};

    //좌표와 크기
    int mX {0}, mY {0}; //맵 기준점
    int mOffsetX {0}, mOffsetY {0}; //기준점에서 오프셋

    int mInitX {0}, mInitY {0}; //맵 시작 위치
    
    int mW {0}, mH {0}; //맵의 크기. 타일 길이 * 타일 개수
    int mXTiles {0}, mYTiles {0}; //축의 타일 개수
    int mTileLen = 100; //타일 한 변 길이
    
    bool mIsRender {false};
    bool mIsRenderUpdate {false};
};

enum class MapType {
    Default, OverMap, SubMap, CityMap
};

struct GameEventContext;
class Map : public Grid {
    public:
    Map() = default;
    ~Map();
    Map(GameContext* gctx, int x, int y, int offsetX, int offsetY, int xTiles, int yTiles, int tileLen, MapType);
    void GenerateMapTiles();
    void GenerateCityTiles();
    
    void Destroy();
    
    GameContext* mGctx {nullptr};

    //이벤트 핸들링
    virtual void HandleEvent(SDL_Event& e, GameContext& gc, float mouseX, float mouseY);
    bool mCanHandleEvent {true};
    
    //업데이트 관련
    bool mIsMapUpdate {true};
    
    //렌더링 관련
    void RenderOnUpdate();
    void RenderEntities();

    SDL_Texture* mTempTex {nullptr}; //베이킹용 임시 텍스처

    //게임 이벤트 처리    

    //턴 제어
    int mCurrentTurn {0};
    //타입
    MapType mMapType {MapType::Default};
    std::vector<MapTile*> mMapTiles; //맵타일들 담는 컨테이너
    std::map<Vector2, MapTile*> mMapTileMap; //xy인덱스로 맵타일을 담는 컨테이너

    //엔티티
    //TODO: 서브맵 클래스 소속으로 바꿔라
    std::vector<Entity*> mNpcs; //맵에 있는 npc들 담는 컨테이너
    std::vector<Entity*> mPawns; //맵에 있는 폰들을 담는 컨테이너

    //맵에 스폰된 아이템들을 스택 형식으로 관리하는 응애
    std::map<int, ItemStack*> mItemStackMap; //int: 타일 아이디

    //지형지물(추가 예정)
};

class Condition;
class Submap : public Map {
    public:
    Submap(GameContext* gctx, int x, int y, int offsetX, int offsetY, int xTiles, int yTiles, int tileLen, MapType);

    void SetDefaultMapEvs(GameContext* gctx);
    void Update();

    void UpdateCond();
    void CompleteCond(int i);

    std::vector<Condition*> mConds;

    //이벤트 처리
    bool HandleGameEvent(GameEventContext* gectx);
    //제약 처리

};

class Overmap : public Map {
    public:
    Overmap(GameContext* gctx, int x, int y, int offsetX, int offsetY, int xTiles, int yTiles, int tileLen, MapType);

    bool HandleGameEvent(GameEventContext* gectx);
    void HandleEvent(SDL_Event& e, GameContext& gc, float mouseX, float mouseY) override;
};

//전방선언
class ToolTip;
class TTFWord;
//타일 클래스
class MapTile {
    public:
    MapTile(int x, int y, int w, int h, std::string path = "images/map/frame.png");
    void Destroy();

    //이벤트 발생
    void ActivateMoveEv();

    void HandleEvent(SDL_Event& e, GameContext& gc, float mouseX, float mouseY);

    //deprecated
    void ChangeTexture(std::string path);

    bool IsPassable();

    int mId = 0; //식별용 타일 아이디

    int mX {0}, mY {0}; //위치와 크기
    int mW, mH; 

    bool mIsEntOn : 1; //엔티티가 있는가?
    bool mIsReserved : 1; //적 npc의 이동 목적지 등으로 선점되었는가?

    MapEvent* mMapEv {nullptr};

    Texture* mTileTex{nullptr}; //타일 텍스처, 항상 렌더링됨.
};

class MapManager {
    public:
    MapManager(GameContext* gctx);

    //오버맵에서 사용할 월드맵 객체다.
    Overmap* mOverMap {nullptr};
    //탐험/전투가 일어나는 맵이다.
    Submap* mSubMap {nullptr};
    //도시의 맵이다.
    Map* mCityMap {nullptr};

    Map* mCurrentMap {nullptr};
};

namespace MapHelper {
    //아이디-좌표 치환
    int GetTIdByFloatXY(float x, float y, Grid* grid); //이 점은 맵의 어느 타일에 있는가?
    int GetTIdByTileXY(Vector2 xy, Grid* grid);
    Vector2 GetTileXY(int tileId, Grid* grid);

    int GetOffsetTileId(int tileId, Grid* grid, int xdis, int ydis);

    std::set<int> GetNearestTileIds(int centerTid, Map* map, unsigned int level); //엔티티 주변의 타일을 구함.
    //레벨이 높아질수록 더 바깥 범위의 타일들을 구함

    int GetClosestTileId(Map* map, int selfTid, std::set<int>& candidateTileIds);

    //브레젠험 
    std::vector<int> GetTilesIdBetween(Map* map, MapTile* tile1, MapTile* tile2); //타일 두개를 이었을때 그 사이에 무슨 타일들이 있는지 구함.
    std::vector<int> GetTilesIdBetween(Map* map, int tileId1, int tileId2);

    std::unordered_map<std::string, int> PosXYByTileId(int id, Grid* grid);

    float GetDistanceBetween(Map* map, int TID1, int TID2);

    //바로 근접한 특정 방향에 있는 타일 아이디를 구하는 녀석
    int GetAdjacentTID(Map* map, Direction dir, int initTID);
};