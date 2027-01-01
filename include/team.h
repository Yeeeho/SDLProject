#pragma once

#include <string>
#include <unordered_map>
#include <json.hpp>
#include <SDL3/SDL.h>

#include "math.h"
#include "game_object.h"
#include "game_object_enum.h"

class Texture;
class Entity;
class Map;
struct GameContext;

//일반 팀
class Team : public GameObject{
    public:
    Team() = default;
    Team(int id);

    Demeanor mDemeanor {Demeanor::Neutral};
    //식별용 아이디
    int mId = 0;
    //게임에서 사용할 이름
    std::string mName {""};
    std::string mCode {""}; //데이터베이스 식별용 코드

    //오버맵에 존재하는가, 렌더링 제어용 플래그
    bool mIsOnMap = false;

    //타일셋 좌표
    Vector2 mTileXy {-1, -1};

    int mTileId {-1};

    //팀 멤버 제한
    int mMaxMember = 4;
    //실제 팀원인 엔티티 객체들을 저장하는 컨테이너
    std::vector<int> mTeamMates;
};

//플레이어(부하) 팀
class PawnTeam : public Team{
    public:
    PawnTeam(int id);

    int supply = 0; //팀이 보유한 보급품량
};

enum class TeamSetting {
    MaxTeam = 32, MaxPawnTeam = 8
};

class MapTile;

using json = nlohmann::json;

class TeamManager {
    public:
    TeamManager(GameContext* gctx);

    //렌더링 관련 함수
    void RenderOnUpdate(Map* map);

    //색인
    Team* GetNpcTeamByTId(int tid);
    PawnTeam* GetPawnTeamByTId(int tid);

    //테이블에 실제 데이터를 할당하고 해제하는 함수
    Team* AllocTeamOnTable(GameContext* gctx, std::string code);
    void DeallocTeamOnTable(int id);
    //우리 팀 할당/해제
    PawnTeam* AllocPTeamOnTable(GameContext* gctx, std::string code);
    void DeallocPTeamOnTable(int id);

    //생성
    void SpawnTeamOnMap(Map* map, Team* team, int id);
    void SpawnTeamOnMap(Map* map, Team* team, Vector2 xy);

    //팀에 엔티티 넣고 빼는 함수
    void PutEntInTeam(Team* team, int entId); //팀에 엔티티 삽입
    void OutEntInTeam(Team* team, int id); //아이디에 해당하는 엔티티 제외

    //포커스
    void FocusTeam(Team* team);

    void LinkEntsToTeam(Team* team, const std::set<int>& entIds); //여러개의 엔티티를 팀이 참조하게 함

    GameContext* mGctx {nullptr};

    Team* mFocusedTeam {nullptr};

    //현재 서브맵에 입장한 팀
    Team* mSubmapTeam {nullptr};

    //업데이트 여부
    bool mIsTeamUpdate = false;

    //팀 데이터베이스
    json mNpcTeamDb;
    json mPawnTeamDb;

    //데이터 테이블
    Team* mNpcTeamTable[static_cast<int>(TeamSetting::MaxTeam)]; //비 플레이어 팀 정보를 저장하는 컨테이너
    PawnTeam* mPawnTeamTable[static_cast<int>(TeamSetting::MaxPawnTeam)]; //플레이어 팀 정보를 저장하는 컨테이너

    //id 테이블
    std::vector<int> mNpcTeamIdTable;
    std::vector<int> mPawnTeamIdTable;

    //임시 텍스처   
    SDL_Texture* mTempTex{nullptr};
};
