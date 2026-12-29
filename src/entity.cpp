#include "pch.h"

#include "math.h"
#include "render.h"
#include "system/system.h"
#include "system/game_json.h"
#include "system/game_random.h"
#include "game_context.h"
#include "object_manager.h"
#include "ui.h"
#include "event_context.h"
#include "map.h"
#include "entity.h"
#include "camera.h"
#include "text.h"
#include "texture.h"
#include "item/item_manager.h"
#include "item/item.h"
#include "skill/skill.h"
#include "skill/skill_enum.h"
#include "ai.h"
#include "util.h"
#include "game_event.h"

using json = nlohmann::json;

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
        mTeamTable[i] = new Team("images/team/null_team.png", i);
        mTeamTable[i]->mName = "null_team";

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

    Team* team = mTeamTable[id];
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
    mTeamTable[id]->mName = "null_team";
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
    for (Team* team : mTeamTable) {
        if (!team->isOnMap) continue; //맵에 존재하는지 플래그

        team->mTeamTex->Render(team->mMapPosX, team->mMapPosY);
    }

    for (PawnTeam* pTeam : mPawnTeamTable) {
        if (!pTeam->isOnMap) continue;

        pTeam->mTeamTex->Render(pTeam->mMapPosX, pTeam->mMapPosY);
    }

    //렌더러 타겟 해제
    SDL_SetRenderTarget(System::sRenderer, NULL);
    //렌더링 완료하면 플래그 변수 초기화
    mIsTeamUpdate = false;
}

void TeamManager::SpawnTeamOnMap(Map *map, Team *team, int id)
{
    team->isOnMap = true;

    //아이디로 좌표를 구한다.
    std::unordered_map<std::string, int> xy;
    xy = MapHelper::PosXYByTileId(id, map);

    team->mMapPosX = map->mOffsetX + map->mTileLen * xy["x"];
    team->mMapPosY = map->mOffsetY + map->mTileLen * xy["y"];
    team->mId = id;

    MapTile* tile = map->mMapTiles[id];
}

void TeamManager::SpawnTeamOnMap(Map *map, Team *team, int x, int y)
{
    team->isOnMap = true;
    team->mMapPosX = x; team->mMapPosY = y;

    //타일 id 구함
    int id = MapHelper::WhatTileOnPoint(x, y, map);
    //타일 아이디 팀에 할당
    team->mTileId = id;

    //타일에 데이터 로드
    //타일 객체 구함
}

void TeamManager::SpawnTeamOnMap(Map *map, Team *team, Vector2 xy)
{
    team->isOnMap = true;
    team->mXy = xy;
    team->mTileId = MapHelper::WhatTileOnPoint(xy.x, xy.y, map);


}

void TeamManager::PutEntInTeam(Team* team, Entity* ent)
{
    //현재 멤버 수가 최대일때
    if (team->mTeamMates.size() == team->mMaxMember) {
        SDL_Log("cannot put entity into team: hitting team member limit");
        return;
    }
    //매개변수 엔티티의 아이디가 팀메이트 엔티티들의 아이디 중 하나와 겹치는 경우
    for (auto teamMate : team->mTeamMates) {
        if (teamMate.first == ent->mId) {
            SDL_Log("cannot put entity into team: entity already in team");
            return;
        } 
    }
    //멤버가 최대가 아닌 경우
    team->mTeamMates.insert({ent->mId, ent});

    std::string message = "current teammates: " + std::to_string(team->mTeamMates.size());
    SDL_Log(message.c_str());
}

void TeamManager::OutEntInTeam(Team *team, int id)
{
    //매개변수 아이디에 해당되는 엔티티를 찾지 못했을 경우
    if (team->mTeamMates.end() == team->mTeamMates.find(id)) {
        SDL_Log("cannot out entity from team: no corresponding entity in team");
        return;
    }
    //팀에서 엔티티 제외
    team->mTeamMates.erase(id);

    std::string message = "current teammates: " + std::to_string(team->mTeamMates.size());
    SDL_Log(message.c_str());
}

EntityManager::EntityManager(GameContext* gc)
{
    mPawnIdTable.reserve((size_t) EntitySetting::MaxPawn);
    for (int i = 0; i < (int)EntitySetting::MaxPawn; i++) {
        mPawnIdTable.push_back(i);
    }

    mNpcIdTable.reserve((size_t)EntitySetting::MaxEnt);
    for (int i = 0; i < (int)EntitySetting::MaxEnt; i++) {
        mNpcIdTable.push_back(i);
    }

    for (int i = 0; i < (int)EntitySetting::MaxEnt; i++) {
        mEntTable[i] = new Npc("null_entity", i);
    }

    for (int i = 0; i < (int)EntitySetting::MaxPawn; i++) {
        mPawnTable[i] = new Pawn(*gc->mObjm, "null_pawn", PawnType::Null, i);
    }

    mAim = new AIManager();
    mEntAI = new AI(gc);
    mGc = gc;
}

//아이디를 자동으로 설정하고 할당하는 함수
Npc* EntityManager::AllocNpcOnTable(GameContext* gctx, std::string code, int subMapX, int subMapY)
{
    int id = ObjectHelper::GetValidIdFrom(mNpcIdTable, (int) EntitySetting::MaxEnt);
    
    return AllocNpcOnTable(gctx, code, id, subMapX, subMapY);
}

//할당 함수 원형
Npc *EntityManager::AllocNpcOnTable(GameContext *gctx, std::string code, int entId, int xMapPos, int yMapPos)
{
    const json& entItems = gctx->mObjm->mJsm->mEntDb["items"]; //데이터베이스 가져오기

    namespace sh = StatHelper;

    json entData;

    //엔티티 코드 확인
    if (entItems.contains(code)) {
        //json에 이름이 포함된 경우
        entData = entItems[code];
    }
    else {
        SDL_Log("entity code not found");
        code = "error_entity";
        entData = entItems[code];
    }

    Npc* ent = mEntTable[entId];

    ent->mId = entId;
    ent->mMapX = xMapPos;
    ent->mMapY = yMapPos;
    ent->mCode = code;

    //데이터 읽고 가져오기
    
    ent->LoadFromData(gctx, entData);
    sh::InitMaxStat(ent);

    //선천적으로 방어력을 가진 경우 패시브 플래그에서 가져오는 걸루..

    std::string message = "entity id: " + std::to_string(entId) + " code: " + code + " is allocated";
    SDL_Log(message.c_str());

    return ent;
}

void EntityManager::AllocNpcOnTable(GameContext *gctx, Grid* grid, int tileId, std::string code)
{
    Point xy = MapHelper::GetPosPoint(tileId, grid);
    AllocNpcOnTable(gctx, code, xy.mX, xy.mY);
}

//자동 아이디 할당
Pawn *EntityManager::AllocPawnOnTable(GameContext *gctx, std::string code, PawnType pType)
{
    int id = ObjectHelper::GetValidIdFrom(mPawnIdTable, (int)EntitySetting::MaxPawn);

    return AllocPawnOnTable(gctx, code, id, pType);
}

//할당 메서드 원형
Pawn *EntityManager::AllocPawnOnTable(GameContext *gctx, std::string code, int pawnId, PawnType pType)
{
    const json& pawnItems = gctx->mObjm->mJsm->mPawnDb["items"];

    namespace sh = StatHelper;

    if (!pawnItems.contains(code)) {
        code = "error_pawn";
        SDL_Log("[ERROR] Alloc Pawn on table: entity code unknown");
    }
    json pawnData = pawnItems[code];

    Pawn* pawn = mPawnTable[pawnId];

    pawn->mId = pawnId;
    pawn->mCode = code;

    pawn->mType = pType;

    pawn->LoadFromData(gctx, pawnData);
    sh::InitMaxStat(pawn);

    namespace eh = EntityHelper;
    //debugging
    pawn->LearnSkill(gctx, "move");
    pawn->LearnSkill(gctx, "punch");
    pawn->LearnSkill(gctx, "pickup");

    std::string message = "pawn id: " + std::to_string(pawnId) + " name: " + code + " is allocated";
    SDL_Log(message.c_str());

    return pawn;
}

void EntityManager::DeallocEntityOnTable(GameContext* gctx, int id)
{
    // ReturnId(mEntTable[id], id);
    ObjectHelper::ReturnIdTo(mNpcIdTable, id);

    AllocNpcOnTable(gctx, "null_entity", -1, -1);
    SDL_Log("deallocated entity, ID: %d", id);
}

void EntityManager::DeallocPawnOnTable(GameContext* gctx, int id)
{
    // ReturnId(mPawnTable[id], id);
    ObjectHelper::ReturnIdTo(mPawnIdTable, id);

    AllocPawnOnTable(gctx, "null_pawn", PawnType::Null);
    SDL_Log("deallocated pawn, ID: %d", id);
}

void EntityManager::KillEntityOnMap(GameContext& gc, Map* map, Entity* ent)
{
    gc.mSkm->mTargets.clear();
    if (ent->mIsOnMap) DespawnEntity(*gc.mObjm, map, ent);

    if (ent->mIsPawn) {
        DeallocPawnOnTable(&gc, ent->mId);
    }
    else {
        DeallocEntityOnTable(&gc, ent->mId);
    }

    //이벤트 발송
    
    if (map->mNpcs.empty() && map->mMapType == MapType::SubMap) {
        gc.mEvm->DispatchEvent(new GameEventContext {EventTarget::Submap, EventDetail::EnemiesDead});
    } 
}

void EntityManager::SpawnEntityOnMap(ObjectManager &objm, Map *map, Entity *ent)
{
    SpawnEntityOnMap(objm, map, ent, ent->mTileId);
}

void EntityManager::SpawnEntityOnMap(ObjectManager &objm, Map *map, Entity *ent, int tileId)
{
    ent->mIsOnMap = true;
    MapTile* tile = map->mMapTiles[tileId]; 
    tile->mIsEntOn = true;

    ent->mTileId = tileId;

    std::unordered_map<std::string, int> xy;
    xy = MapHelper::PosXYByTileId(tileId, map);

    ent->mMapX = map->mOffsetX + map->mTileLen * xy["x"];
    ent->mMapY = map->mOffsetY + map->mTileLen * xy["y"];
    std::string message = "entity spawned at: " + std::to_string(ent->mMapX) + ", " + std::to_string(ent->mMapY);
    SDL_Log(message.c_str());

    //맵 엔티티 컨테이너에 엔티티를 추가한다.
    if (ent->mIsPawn) map->mPawns.push_back(ent);
    else map->mNpcs.push_back(ent);
}

//엔티티 스폰의 정확히 반대 역할을 한다.
void EntityManager::DespawnEntity(ObjectManager &objm, Map *map, Entity *ent)
{
    ent->mIsOnMap = false;
    int tid = ent->mTileId;
    MapTile* tile = map->mMapTiles[tid];
    tile->mIsEntOn = false;
    if (ent->mIsPawn) {
        int i = 0;
        for (Entity* p : map->mPawns) {
            if (p->mId == ent->mId) {
                map->mPawns.erase(map->mPawns.begin() + i);
                break;
            }
            i++;
        }
    }
    else {
        int i = 0;
        for (Entity* npc : map->mNpcs) {
            if (npc->mId == ent->mId) {
                map->mNpcs.erase(map->mNpcs.begin() + i);
                break;
            }
            i ++;
        }
    }
}

bool EntityManager::PickUpItemFromMap(GameContext& gc, int tileId, int itemId, Pawn *p)
{
    bool itemPicked = false;

    Item* target = gc.mObjm->mItm->PopSpecificItem(gc.mMapm->mCurrentMap, tileId, itemId);
    LogUI* log = gc.mUim->mLogUI;

    if (target == nullptr) {
        SDL_Log("pickup item: item was nullptr!");
        return itemPicked;
    }

    PickUpItem(gc, p, target);
    
    std::string message = "picked item id: " + std::to_string(itemId);
    SDL_Log(message.c_str());
    itemPicked = true;
    return itemPicked;
}

bool EntityManager::PickUpItem(GameContext& gc, Pawn *p, Item *item)
{
    bool success = false;

    p->mInventory[item->mId] = item;
    
    LogUI* log = gc.mUim->mLogUI;
    if ((int) p->mInventory.size() == System::sInvCap) {
        SDL_Log("pick up item: inventory full!");
        log->AddMessage("인벤토리가 가득 찼습니다!", System::kY);
        return false;
    }
    
    item->mTileId = (int) p->mInventory.size() - 1;
    success = true;
    return success;
}

bool EntityManager::EraseFromInv(Pawn *p, int itemId)
{
    bool success = false;

    Item* item = p->mInventory[itemId]; //아이템 캐싱
    //실제 삭제
    p->mInventory.erase(itemId);

    //아이템 타일 위치 조정(이렇게 해서 정렬함)
    for (auto itemPair : p->mInventory) {
        //타일 id가 타겟 아이템보다 큰 객체들을 대상으로 타일 id를 하나씩 감소시킨다.
        if (itemPair.second->mTileId > item->mTileId) {
            itemPair.second->mTileId -= 1;
        }
    }
    success = true;
    return success;
}

bool EntityManager::EquipItem(GameContext &gc, Pawn* p, Equipment* eq)
{
    bool success = false;

    //내가 장비한 장비들 중 같은 장비 타입인 것들을 순회한다.
    for (auto range = p->mEqs.equal_range(eq->mEqType); range.first != range.second;
    range.first++) 
    {
        Equipment* targetEq = range.first->second;
        //조건을 검색해 이미 장비하고 있는 무언가가 있다면 continue 한다.
        if (targetEq != nullptr) continue;
        //장비 슬롯이 비어있을 경우
        range.first->second = eq; //장비한게 없다면 mEq 맵에 매개변수 장비를 할당해준다.
        break;
    }
    SDL_Log("item equipped");

    //장비 슬롯 객체의 정보도 업데이트한다.
    CharacterSheetUI* cui = gc.mUim->mCharacterSheet;
    for (auto range = cui->mInvUI->mSlotInfos.equal_range(eq->mEqType);
        range.first != range.second; range.first++) 
    {
        SlotInfo& si = range.first->second;
        if (si.mEqId != 0) continue; //슬롯의 장비 아이디가 0이면 장비가 없음. 반대의 경우 continue
        si.mEqId = eq->mId;
        cui->mInvUI->LoadEqToolTip(si);
        success = true;
        break;
    }
    SDL_Log("equipment slot info updated");

    cui->mIsRenderUpdate = true;
    return success;
}

bool EntityManager::EquipItem(GameContext *gctx, Entity *ent, Equipment *eq)
{
    bool success = false;

    //내가 장비한 장비들 중 같은 장비 타입인 것들을 순회한다.
    for (auto range = ent->mEqs.equal_range(eq->mEqType); range.first != range.second;
    range.first++) 
    {
        Equipment* targetEq = range.first->second;
        //조건을 검색해 이미 장비하고 있는 무언가가 있다면 continue 한다.
        if (targetEq != nullptr) continue;
        //장비 슬롯이 비어있을 경우
        range.first->second = eq; //장비한게 없다면 mEq 맵에 매개변수 장비를 할당해준다.
        success = true;
        break;
    }
    SDL_Log("item equipped");
    return success;
}

bool EntityManager::UnequipItem(GameContext &gc, Pawn *p, int itemId)
{
    bool success = false;

    namespace eh = EntityHelper;
    Equipment* eq = nullptr;
    
    //매개변수 아이디와 일치하는 장비를 찾는다.
    for (auto iter = p->mEqs.begin(); iter != p->mEqs.end(); iter++) {
        if (iter->second == nullptr) continue;
        if (iter->second->mId == itemId) {
            eq = iter->second;
            
            iter->second = nullptr;
            break;
        }
    }
    //만약 장비를 찾지 못했다면 즉시 반환.
    if (eq == nullptr) {
        SDL_Log("unequip item: cannot find item id param from equipments!");
        return false;
    }
    //슬롯 참조 데이터도 초기화한다.
    InventoryUI* inv = gc.mUim->mCharacterSheet->mInvUI;
    SlotInfo si;
    for (auto iter = inv->mSlotInfos.begin(); iter != inv->mSlotInfos.end(); iter++) {
        if (iter->second.mEqId == itemId) {
            iter->second.mEqId = 0;
            si = iter->second;
            SDL_Log(std::to_string(iter->second.mEqId).c_str());
            break;
        }
    }
    CharacterSheetUI* cui = gc.mUim->mCharacterSheet;
    SDL_Log("item unequipped");
    cui->mInvUI->LoadEqToolTip(si);
    cui->mIsRenderUpdate = true;
    success = true;
    return success;
}

void EntityManager::Update(ObjectManager &objm)
{
}

void EntityManager::HandleEvent(SDL_Event &e, GameContext& gc, Map* map, float mouseX, float mouseY)
{   
    if (!mCanHandleEvent) return;
    //카메라 오프셋 계산
    mouseX += map->mCam->mSight.x;
    mouseY += map->mCam->mSight.y;

    //각 엔티티에 대해 이벤트 핸들링
    for (Entity* p : map->mPawns) {
        HandleEntityEvent(e, gc, map, p, mouseX, mouseY);
    }
    for (Entity* npc : map->mNpcs) {
        HandleEntityEvent(e, gc, map, npc, mouseX, mouseY);
    }
}

void EntityManager::HandleEntityEvent(SDL_Event &e, GameContext &gc, Map *map, Entity *ent, float mx, float my)
{
    //엔티티 이벤트 핸들러는 포커스 상태만 제어함
    if (!System::sIsLeftMouseClicked || e.type != SDL_EVENT_MOUSE_BUTTON_UP) return; //마우스가 올라갔을때 감지

    MapTile* tile = map->mMapTiles[ent->mTileId]; //타일 기준으로 이벤트 핸들링
    Math ph;
    bool mouseIn = ph.IsPointInSquare(mx, my, tile->mX, tile->mY, tile->mW, tile->mH);
    if (!mouseIn) return;

    namespace skh = SkillHelper;
    //스킬이 준비되었다면 클릭된 엔티티는 타겟이 된다.
    if (gc.mSkm->mIsSkillReady) {
        json sd = gc.mSkm->mSkillData;
        Skill* sk = gc.mSkm->mSkill;
        int tn = skh::GetSkillTargetNum(sd, sk);

        if (gc.mSkm->mTargets.size() > tn) {
            //최대 타겟 개수를 넘어가면 리턴함.
            return; 
        }

        gc.mSkm->SetTarget(ent);
        SDL_Log("skill target entity set");
        return;
    } 
    
    FocusEntity(gc, map, ent);
}

void EntityManager::FocusEntity(GameContext &gc, Map *map, Entity *ent)
{
    std::string message = "focusing on " + ent->mName;
    SDL_Log(message.c_str());
    
    //TODO: 미리 로드해놔라
    //엔티티 태도에 따라 포커스 텍스처를 변경.
    gc.mUim->mFocusIcon->SetRenderTarget(ent);
    gc.mUim->mFocusIcon->ChangeByDemeanor(ent);
    gc.mUim->mFocusIcon->mIsRender = true;

    gc.mUim->mTileHLUI->ClearTileIds();
    gc.mUim->mBCUI->UpdateUI(ent);

    //포커스 엔티티 캐싱
    mFocusedEnt = ent;
    //아군이 아닐 경우 타일 범위 렌더링 끔
    if (!ent->mIsPawn) gc.mUim->mTileHLUI->mIsRenderBetweenTiles = false;
    else mFocusedPc = static_cast<Pawn*>(ent);
    gc.mUim->mQSUI->Activate();
    
    //이전 엔티티와 같은 경우
    if (ent == mPrevFocusedEnt)  {
        //포커스된 엔티티를 한번 더 클릭했을 경우 
        mPrevFocusedEnt = ent;
        if (!ent->mIsPawn) return; //아군이 아니면 반환함. 
        SDL_Log("one more click on focused pawn");
        Pawn* p = static_cast<Pawn*>(ent);
        //스킬 ui등을 표시.
        gc.mUim->mCharacterSheet->Activate();
        gc.mEvCtx->mIsEventHandled = true;
    }

    mPrevFocusedEnt = ent;
}

//모든 맵에 있는 엔티티들을 로딩하는 메서드
void EntityManager::RenderEntities(Map *map)
{
    for (Entity* ent : mEntTable) {
        if (!ent->mIsOnMap) continue;
        RenderEntity(ent, map);
    }

    for (Pawn* pawn : mPawnTable) {
        if (!pawn->mIsOnMap) continue;
        RenderEntity(pawn, map);
    }
}

void EntityManager::RenderEntity(Entity *ent, Map* map)
{
    json entItems;
    if (ent->mIsPawn) entItems = mGc->mObjm->mJsm->mPawnDb["items"];
    else entItems = mGc->mObjm->mJsm->mEntDb["items"];

    std::string ssName = JsonHelper::GetString(entItems[ent->mCode], "ss_name");
    // SDL_Log(ssName.c_str());

    mGc->mSpsm->RenderSprite(ssName, ent->mCode + ".png",
        ent->mMapX - map->mCam->mSight.x, ent->mMapY - map->mCam->mSight.y,
        (float) map->mTileLen, (float) map->mTileLen
    );
}

Entity::Entity(std::string name, int id)
{
    mId = id;
}

bool Entity::LearnSkill(GameContext* gctx, std::string skillCode)
{
    SDL_Log("current skill num: %d",(int) mSkills.size());
    if ((int) mSkills.size() >= System::sSkillMemCap) {
        SDL_Log("[INFO] skill mem cap reached, returning");
        return false;
    }

    json sd = SkillHelper::GetSkillData(gctx->mSkm->mSkillDb, skillCode);
    
    Skill* skill = new Skill(skillCode, sd["name"].get<std::string>());
    mSkills.push_back(skill);

    return true;
}

bool Entity::UnlearnSkill(GameContext *gctx, Skill *skill)
{
    SDL_Log("[INFO] unlearning skill..");
    auto iter = std::find(mSkills.begin(), mSkills.end(), skill);

    if (iter != mSkills.end()) {
        mSkills.erase(iter);
        return true;
    }

    return false;
}

Skill *Entity::GetRandomSkill(GameContext* gctx, std::string type)
{
    namespace skh = SkillHelper;

    std::vector<Skill*> targetSkills;

    for (Skill* skill : mSkills) {
        std::string stype = skh::GetSkillType(gctx, skill->mCode);
        if (stype == type) {
            targetSkills.push_back(skill);
        }
    }

    //임시 버퍼에 아무것도 없다면 반환한다.
    if (targetSkills.empty()) {
        SDL_Log("Get random skill: uh no skill with curresponding skill type boi");
        return new Skill("error", "error");
    }

    Random rnd;
    int randIdx = rnd.IDistribution(0, (int) targetSkills.size() - 1);

    return targetSkills[randIdx];
}

//pc 생성자
Pawn::Pawn(const ObjectManager& objm, std::string name, PawnType pType, int id)
{  
    mId = id;
    mName = name;
    mIsPawn = true;
    mDemeanor = Demeanor::Friendly;

    mHead.mCount = 1;
    mTorso.mCount = 1;
    mLower.mCount = 1;
    mHand.mCount = 2;
    mFoot.mCount = 2;

    //지금은 하드코딩 했는데 나중에는 인간 디폴트 데이터를 불러오게 할 수도 있다.
    mStr = 10;
    mEnd = 10;
    mPer = 10;
    mDex = 10;
    mAgi = 10;
    mWil = 10;
    mInt = 10;
    mSpd = 10;

    mEqs.insert({EqType::Head, nullptr});
    mEqs.insert({EqType::Back, nullptr});
    mEqs.insert({EqType::Torso, nullptr});
    mEqs.insert({EqType::Leg, nullptr});
    mEqs.insert({EqType::Hand, nullptr});
    mEqs.insert({EqType::Hand, nullptr});
    mEqs.insert({EqType::Foot, nullptr});
    mEqs.insert({EqType::Foot, nullptr});
    mEqs.insert({EqType::Weapon, nullptr});
    mEqs.insert({EqType::Weapon, nullptr});
}

void Pawn::LoadFromData(GameContext *gctx, json &pawnData)
{
    mName = pawnData["name"].get<std::string>();
}

void StatHelper::InitMaxStat(Entity *ent)
{
    ent->mCurHp = GetMaxHp(ent);
    ent->mCurAp = GetMaxAp(ent);
    ent->mCurSp = GetMaxSp(ent);
}

int StatHelper::GetMaxHp(Entity *ent)
{
    int ret = ent->mEnd * 7 + ent->mWil * 3;
    return ret;
}

int StatHelper::GetMaxSp(Entity *ent)
{
    int ret = ent->mEnd * 7 + ent->mStr * 3;
    return ret;
}

int StatHelper::GetMaxAp(Entity *ent)
{
    int ret = ent->mSpd * 10;
    return ret;
}

float StatHelper::GetTotalWeight(Entity *ent)
{
    float weight = 0;
    //장비의 무게 합산
    for (auto eq : ent->mEqs) {
        if (eq.second == nullptr) continue;
        weight += eq.second->mWeight;
    }
    //TODO:
    //종족값에 따라 무게 추가
    //인벤토리 아이템에 따라 무게 추가
    //패시브, 임시 효과에 따라 무게 추가

    return weight;
}

int StatHelper::GetMediumWeightLimit(Entity *ent)
{
    return ent->mStr * 5;
}

int StatHelper::GetMaxWeightLimit(Entity *ent)
{
    return ent->mStr * 10;
}

int StatHelper::GetApPerTileMove(Entity *ent)
{
    //페널티가 없는 무게의 하한일 경우
    if (ent->mWeight < (float) GetMediumWeightLimit(ent)) {
        return 50;
    }
    //최대 무게의 하한일 경우
    else if (ent->mWeight < (float) GetMaxWeightLimit(ent)) {
        return 100;
    }
    //중량 초과
    else {
        return 9999;
    }
}

int StatHelper::GetTotalArmor(Entity *ent)
{
    //장비의 방어력 합산
    int armor = 0;
    for (auto eq : ent->mEqs) {
        if (eq.second == nullptr) continue;
        armor += eq.second->mArmor;
    }
    //TODO:
    //패시브 플래그에 따라 방어력 추가
    //임시 효과에 따라 방어력 추가
    //종족값에 따라 방어력 추가

    return armor;
}

//아직 덜만듬
int StatHelper::GetHpRegen(Entity *ent)
{
    return 0;
}

//아직 덜만듬
int StatHelper::GetSpRegen(Entity *ent)
{
    return 50;
}

//턴 지나면 최대로 회복
int StatHelper::GetApRegen(Entity *ent)
{
    int ret = GetMaxAp(ent);
    return ret;
}

SDL_Color EntityHelper::GetDemeanorColor(Entity *ent)
{
    if (ent->mDemeanor == Demeanor::Friendly) return {0x40, 0xB0, 0x40, 0xFF};
    else if (ent->mDemeanor == Demeanor::Hostile) return {0xB0, 0x40, 0x40, 0xFF};
    else if (ent->mDemeanor == Demeanor::Neutral) return {0xB0, 0xB0, 0x40, 0xFF};
    else {
        SDL_Log("entity util: cannot find demeanor type of entity");
        return {0xFF, 0xFF, 0xFF, 0xFF};
    }
}

SDL_Color EntityHelper::GetRDemeanorColor(Entity *ent)
{
    if (ent->mDemeanor == Demeanor::Friendly) return {0xB0, 0x40, 0x40, 0xFF};
    else if (ent->mDemeanor == Demeanor::Hostile) return {0x40, 0xB0, 0x40, 0xFF};
    else if (ent->mDemeanor == Demeanor::Neutral) return {0xB0, 0xB0, 0x40, 0xFF};
    else {
        SDL_Log("entity util: cannot find demeanor type of entity");
        return {0xFF, 0xFF, 0xFF, 0xFF};
    }
}

Equipment *EntityHelper::GetEquipment(Pawn *p, int itemId)
{
    Equipment* eq = nullptr;
    
    for (auto eqPair : p->mEqs) {
        if (eqPair.second == nullptr) continue;
        if (eqPair.second->mId == itemId) {
            eq = eqPair.second;
            break;
        }
    }

    return eq;
}

void EntityHelper::SetSkill(GameContext* gc, Entity* ent, std::string skillCode)
{
    json sd = SkillHelper::GetSkillData(gc->mSkm->mSkillDb, skillCode);
    
    Skill* skill = new Skill(skillCode, sd["name"].get<std::string>());
    ent->mSkills.push_back(skill);
}

Npc::Npc(std::string name, int id) :
Entity(name, id)
{
}

void Npc::ClearSkCtxQueue()
{
    while (!mSkillCtxQueue.empty()) {
        delete mSkillCtxQueue.front();
        mSkillCtxQueue.front() = nullptr;
        mSkillCtxQueue.pop();
    }
}

void Npc::LoadFromData(GameContext *gctx, json &npcData)
{
    namespace sh = StatHelper;

    mName = npcData["name"].get<std::string>();

    //스킬 가져오기
    json entSkills = npcData["skills"];
    for (json skill : entSkills) {
        std::string skillcode = skill.get<std::string>();
        LearnSkill(gctx, skillcode);
    }
    
    mStr = npcData["str"].get<int>();
    mEnd = npcData["end"].get<int>();
    mDex = npcData["dex"].get<int>();
    mAgi = npcData["agi"].get<int>();
    mWil = npcData["wil"].get<int>();
    mSpd = npcData["spd"].get<int>();

    //최대체력, 최대행동력은 스탯에 따라 결정
}
