#include "pch.h"

#include "team.h"
#include "texture.h"
#include "system/system.h"
#include "system/game_json.h"
#include "object_manager.h"
#include "game_context.h"
#include "render.h"
#include "map.h"
#include "entity.h"
#include "camera.h"


Team::Team(std::string path, int id)
{
    mId = id;

    mTeamTex = new Texture();
    if (mTeamTex->LoadFromFile(path) == false) {
        std::string message = path + " not loaded";
        SDL_Log(message.c_str());
    }
}

PawnTeam::PawnTeam(std::string path, int id)
{
    mId = id;

    mTeamTex = new Texture();
    if (mTeamTex->LoadFromFile(path) == false) {
        std::string message = path + " not loaded";
        SDL_Log(message.c_str());
    }
}

TeamManager::TeamManager()
{
    JsonHelper::LoadJsonFile(mNpcTeamDb, "data/team/npc_team.json");
    JsonHelper::LoadJsonFile(mPawnTeamDb, "data/team/pawn_team.json");

    mNpcTeamIdTable.reserve((size_t)TeamSetting::MaxTeam);
    for (int i = 0; i <(int)TeamSetting::MaxTeam;  i++) {
        mNpcTeamTable[i] = new Team("images/team/null_team.png", i);
        mNpcTeamTable[i]->mName = "null_team";

        mNpcTeamIdTable.push_back(i);
    }

    mPawnTeamIdTable.reserve((size_t)TeamSetting::MaxPawnTeam);
    for (int i = 0; i <(int)TeamSetting::MaxPawnTeam; i++) {
        mPawnTeamTable[i] = new PawnTeam("images/team/null_team.png", i);
        mPawnTeamTable[i]->mName = "null_pawn_team";
    
        mPawnTeamIdTable.push_back(i);
    }

    TextureManager tm;
    mTempTex = tm.CreateTempTexture(System::sRenderer,
        System::sWindowWidth + 4000, System::sWindowHeight + 4000
    );
}

//아직 로직 더 필요함.
Team* TeamManager::AllocTeamOnTable(GameContext* gctx, std::string code)
{
    int id = ObjectHelper::GetValidIdFrom(mNpcTeamIdTable, (int)TeamSetting::MaxTeam);

    const json& pteamDatas = mPawnTeamDb["items"];
    const json& teamDatas = mNpcTeamDb["items"];

    json teamdata;
    if (teamDatas.contains(code)) teamdata = teamDatas[code];
    else teamdata = teamDatas["error_team"];

    Team* team = mNpcTeamTable[id];
    team->mId = id;
    team->mCode = code;
    team->mName = JsonHelper::GetString(teamdata, "name");

    team->mTeamTex->LoadFromFile(JsonHelper::GetString(teamdata, "img_path"));

    SDL_Log("[INFO] npc team allocated: code: %s, id: %d", code.c_str(), id);

    return team;
}

void TeamManager::DeallocTeamOnTable(int id)
{
    ObjectHelper::ReturnIdTo(mNpcTeamIdTable, id);
    mNpcTeamTable[id]->mName = "null_team";
}

PawnTeam* TeamManager::AllocPTeamOnTable(GameContext* gctx, std::string code)
{
    int id = ObjectHelper::GetValidIdFrom(mPawnTeamIdTable, (int)TeamSetting::MaxPawnTeam);

    const json& pteamDatas = mPawnTeamDb["items"];
    const json& teamDatas = mNpcTeamDb["items"];

    json pteamdata;
    if (pteamDatas.contains(code)) {
        pteamdata = pteamDatas[code];
    }
    else pteamdata = pteamDatas["error_team"];

    PawnTeam* pteam = mPawnTeamTable[id];
    pteam->mId = id;
    pteam->mCode = code;
    pteam->mName = JsonHelper::GetString(pteamdata, "name");

    pteam->mTeamTex->LoadFromFile(JsonHelper::GetString(pteamdata, "img_path"));

    SDL_Log("[INFO] pawn team allocated: code: %s, id: %d", code.c_str(), id);

    return pteam;
}

void TeamManager::DeallocPTeamOnTable(int id)
{
    ObjectHelper::ReturnIdTo(mPawnTeamIdTable, id);
    mPawnTeamTable[id]->mName = "null_pawn_team";
}

void TeamManager::RenderOnUpdate(Map* map)
{
    if (mIsTeamUpdate == false) {
        SDL_RenderTexture(System::sRenderer , mTempTex, &map->mCam->mSight, nullptr);
        return;
    }

    SDL_Log("teammanager render update");

    RenderManager rm;
    rm.SetRenderTarget(System::sRenderer, mTempTex);

    //실제 렌더링 로직, 아직 미구현
    for (Team* team : mNpcTeamTable) {
        if (!team->mIsOnMap) continue; //맵에 존재하는지 플래그

        team->mTeamTex->Render(team->mMapPosX, team->mMapPosY);
    }

    for (PawnTeam* pTeam : mPawnTeamTable) {
        if (!pTeam->mIsOnMap) continue;

        pTeam->mTeamTex->Render(pTeam->mMapPosX, pTeam->mMapPosY);
    }

    //렌더러 타겟 해제
    SDL_SetRenderTarget(System::sRenderer, NULL);
    //렌더링 완료하면 플래그 변수 초기화
    mIsTeamUpdate = false;
}

void TeamManager::SpawnTeamOnMap(Map *map, Team *team, int id)
{
    team->mIsOnMap = true;

    //아이디로 좌표를 구한다.
    std::unordered_map<std::string, int> xy;
    xy = MapHelper::PosXYByTileId(id, map);

    team->mMapPosX = map->mOffsetX + map->mTileLen * xy["x"];
    team->mMapPosY = map->mOffsetY + map->mTileLen * xy["y"];
    team->mId = id;

    MapTile* tile = map->mMapTiles[id];
}

void TeamManager::SpawnTeamOnMap(Map *map, Team *team, Vector2 xy)
{
    team->mIsOnMap = true;

    //절대 좌표 갱신
    team->mMapPosX = map->mOffsetX + map->mTileLen * xy.x;
    team->mMapPosY = map->mOffsetY + map->mTileLen * xy.y;

    //위치 정보 갱신
    team->mTileId = MapHelper::GetTIdByTileXY(xy, map);
    team->mXy = xy;
    SDL_Log("[INFO] spawned team at  TID: %d, x: %d, y: %d", team->mTileId, xy.x, xy.y);
}

void TeamManager::PutEntInTeam(Team* team, int entId)
{
    //현재 멤버 수가 최대일때
    if ((int) team->mTeamMates.size() == team->mMaxMember) {
        SDL_Log("cannot put entity into team: hitting team member limit");
        return;
    }
    //매개변수 엔티티의 아이디가 팀메이트 엔티티들의 아이디 중 하나와 겹치는 경우
    for (int tmId : team->mTeamMates) {
        if (tmId == entId) {
            SDL_Log("cannot put entity into team: entity already in team");
            return;
        } 
    }
    //멤버가 최대가 아닌 경우
    team->mTeamMates.push_back(entId);

    std::string message = "current teammates: " + std::to_string((int)team->mTeamMates.size());
    SDL_Log(message.c_str());
}

void TeamManager::OutEntInTeam(Team *team, int id)
{
    //매개변수 아이디에 해당되는 엔티티를 찾는다.
    auto it = std::find(
        team->mTeamMates.begin(), team->mTeamMates.end(),
        id
    );

    if (it == team->mTeamMates.end()) {
        SDL_Log("[ERROR] No corresponding id in teammates");
        return;
    }

    team->mTeamMates.erase(it);

    std::string message = "current teammates: " + std::to_string(team->mTeamMates.size());
    SDL_Log(message.c_str());
}

void TeamManager::LinkEntsToTeam(Team *team, const std::set<int>& entIds)
{
    for (int entId : entIds) {
        PutEntInTeam(team, entId);
    }
}
