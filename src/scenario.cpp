#include "pch.h"

#include "system/system.h"
#include "game_context.h"
#include "game_state.h"
#include "game_event.h"
#include "system/game_json.h"
#include "object_manager.h"
#include "item/item_manager.h"
#include "turn.h"
#include "map.h"
#include "city.h"
#include "scenario.h"
#include "text.h"
#include "texture.h"
#include "ui.h"
#include "entity.h"
#include "team.h"
#include "skill/skill.h"

using json = nlohmann::json;

void Scenario::LoadScenarioData(GameContext& gc)
{
}

void Scenario::LoadSubMap(GameContext& gc)
{
}

void Scenario::LoadOverMap(GameContext& gc)
{
}

void Scenario::LoadCityMap(GameContext& gc)
{
}

void Scenario::Update(GameContext& gc)
{
}

void Scenario::StaticSpawn(GameContext *gctx, Map *map, json &items)
{
    for (json& item : items) {
        if (JsonHelper::GetString(item, "type") == "single_ent") {
            SDL_Log("scenario: spawning single entity");
            SpawnEntity(gctx, map, item);
        }
        else if (JsonHelper::GetString(item, "type") == "single_item") {
            //시나리오 데이터에서 코드, 아이템타입, 타일 아이디를 구한다.
            SpawnItem(gctx, map, item);
        }

        else if (JsonHelper::GetString(item, "type") == "team") {
            SpawnTeam(gctx, static_cast<Overmap*>(map), item);
        }
    }
}

void Scenario::SpawnTeam(GameContext *gctx, Overmap *map, json &teamdata)
{
    TeamManager* teamm = gctx->mObjm->mTeamm;
    bool isPawnTeam = JsonHelper::GetBool(teamdata, "is_pawn_team");
    std::string code = JsonHelper::GetString(teamdata, "code");

    //xy좌표를 데이터에서 찾는다.
    int x {-1}; int y {-1};
    if (teamdata.contains("xy")) {
        json xy = teamdata["xy"];
        x = xy[0].get<int>();
        y = xy[1].get<int>();
    }
    else {
        SDL_Log("[ERROR] scenario spawn team: cannot find xy pos in data");
    }

    

    if (isPawnTeam) {
        PawnTeam* pteam = teamm->AllocPTeamOnTable(gctx, code);
        teamm->SpawnTeamOnMap(map, pteam, Vector2 {x, y});
    }
    else {
        Team* team = teamm->AllocTeamOnTable(gctx, code);
        teamm->SpawnTeamOnMap(map, team, Vector2 {x, y});
    }
}

void Scenario::SpawnEntity(GameContext *gctx, Map *map, json entdata)
{
    std::string code = JsonHelper::GetString(entdata, "code");
    std::string demeanor = JsonHelper::GetString(entdata, "demeanor");
    bool isPawn = JsonHelper::GetBool(entdata, "is_pawn");
    int tileId = JsonHelper::GetInt(entdata, "tile_id");

    Entity* ent {nullptr};
    //pc를 생성하는 경우 
    if (isPawn) {
        bool isUnique = JsonHelper::GetBool(entdata, "is_unique");
        if (isUnique) ent = gctx->mObjm->mEntm->AllocPawnOnTable(gctx, code, PawnType::Unique); 
        else ent = gctx->mObjm->mEntm->AllocPawnOnTable(gctx, code, PawnType::Procedural); 
    }
    //npc를 생성하는 경우
    else ent = gctx->mObjm->mEntm->AllocNpcOnTable(gctx, code, -1, -1);
    
    //태도를 결정한다.
    if (demeanor == "hostile") ent->mDemeanor = Demeanor::Hostile;
    else if (demeanor == "friendly") ent->mDemeanor = Demeanor::Friendly;
    else if (demeanor == "neutral") ent->mDemeanor = Demeanor::Neutral;
    gctx->mObjm->mEntm->SpawnEntityOnMap(*gctx->mObjm, map, ent, tileId);
}
void Scenario::SpawnItem(GameContext *gctx, Map *map, json itemdata)
{
    ItemHelper ih;
    std::string code = JsonHelper::GetString(itemdata, "code");
    std::string itype = JsonHelper::GetString(itemdata, "item_type");
    ItemType itemType = ih.GetItemType(itype);
    int tileId = JsonHelper::GetInt(itemdata, "tile_id");
    
    Item* it {nullptr};
    if (itemType == ItemType::Equipment) {
        EqType et = ih.GetEqType(itemdata);
        it = gctx->mObjm->mItm->MakeEq(*gctx->mObjm, code, et);
    }
    else {
        it = gctx->mObjm->mItm->MakeItem(*gctx->mObjm, code, itemType);
    }
    //구한 데이터를 기반으로 아이템 객체를 생성하고 맵에 스폰한다.
    gctx->mObjm->mItm->SpawnItemOnMap(map, tileId, it);
}

void Scenario::UpdateScenario(GameContext& gc)
{
    if (!mIsScUpdate) return;

    SDL_Log("update scenario");

    ScenarioHelper snh;
    json section = mData["items"][mScProgress];
    namespace jh = JsonHelper;

    std::string sType = JsonHelper::GetString(section, "type");
    std::string message = "scenario type: " + sType;
    SDL_Log(message.c_str());

    if (sType == "utility") {
        UtilityUpdate(&gc, section);
        mScProgress += 1;
        return;
    }

    if (sType == "dialogue") {
        mIsDialogueUpdate = true;
        //어느 섹션의 대화인지를 찾아서 가져온다.
        JsonHelper::LoadJsonFile(mDialogue, JsonHelper::GetString(section, "path"));
        
        std::string dSection = JsonHelper::GetString(section, "d_section");
        mDialogueSection = mDialogue["items"][dSection];
    }
    else if (sType == "continue_dialogue") {
        //로딩을 하지 않고 섹션만 다시 찾는다.
        std::string dSection = JsonHelper::GetString(section, "d_section");
        mDialogueSection = mDialogue["items"][dSection];

        mIsDialogueUpdate = true;
        gc.mUim->mDialogueUI->mIsRenderUpdate = true;
    }
    else if (sType == "static_spawn") {
        Map* map {nullptr};
        
        std::string where = JsonHelper::GetString(section, "where");

        //어떤 맵에 스폰할지 결정한다.
        map = snh.GetMap(gc, where);
        json items = section["items"];
        StaticSpawn(&gc, map, items);

        //시나리오 업데이트
        mScProgress += 1; //시나리오를 자동으로 진행시키고,
        return; //업데이트 플래그가 참인 상태로 리턴하여 즉시 다음 섹션으로 이동한다.
    }
    else if (sType == "wait") {
        //일단 전투시스템부터 만들자
        if (section.contains("cond")) {
            json& conds = section["cond"];

            for (json& cond : conds) {
                //cond 데이터 읽기
                std::string condType = jh::GetString(cond, "type");
                std::string where = jh::GetString(cond, "where");

                std::vector<CondRestriction> restrictions;
                for (json restriction : cond["restrictions"]) {
                    std::string rest = restriction.get<std::string>();
                    restrictions.push_back(COND_RESTRICTION_MAP.at(rest));
                }

                std::vector<std::string> details;
                 for (json detail : cond["details"]) {
                    details.push_back(detail.get<std::string>());
                }

                std::vector<GameObject*> targets;

                //컨디션 객체 필드를 선언
                
                if (where == "submap") gc.mScm->PublishCondition(new Condition(condType, details, targets, restrictions), gc.mMapm->mSubMap);
            }
        }
    }

    mIsScUpdate = false;
}

void Scenario::UtilityUpdate(GameContext* gc, json &section)
{
    namespace jh = JsonHelper;
    TeamManager* teamm = gc->mObjm->mTeamm;

    std::string detail = jh::GetString(section, "detail");
    
    if (detail == "update_turn") gc->mTurnm->UpdateTurn();

    if (detail == "ent_team_link") {
        int teamId = jh::GetInt(section, "team_id");
        bool isPTeam = jh::GetBool(section, "is_pawn_team");
        json& entIds = section["ent_ids"];

        if (isPTeam) {
            PawnTeam* pteam = teamm->mPawnTeamTable[teamId];

            for (json& entId : entIds) {
                teamm->PutEntInTeam(pteam, entId.get<int>());
            }
        }

        else if (section.contains("npc_ids")) {
            Team* npcteam = teamm->mNpcTeamTable[teamId];

            for (json& entId : entIds) {
                teamm->PutEntInTeam(npcteam, entId.get<int>());
            }
        }

        SDL_Log("[INFO] scenario: linked entities to team");
    }
}

void Scenario::UpdateDialogue(GameContext& gc, json data)
{
    if (!mIsDialogueUpdate) return;
    

    gc.mUim->mDialogueUI->mDialogueBody->mTui->ClearTexts();
    
    json d = data[mDialogueProgress];
    std::string dType = JsonHelper::GetString(d, "type");
    
    //색깔 캐싱
    SDL_Color tc = {0x00, 0xB0, 0x00, 0xFF};
    SDL_Color white = {0xF0, 0xF0, 0xF0, 0xFF};

    if (dType == "narration") {
                
        std::string text = JsonHelper::GetString(d, "text");
        gc.mUim->mDialogueUI->SetUI(text);
        mDialogueProgress += 1;

        gc.mUim->mDialogueUI->mIsRender = true;
    }
    else if (dType == "player_line") {
        TTFWord name = TTFWord("당신", white, System::sFont);
        std::string text = JsonHelper::GetString(d, "text");
        gc.mUim->mDialogueUI->SetUI(gc.mUim->mDialogueUI->mSpkrBlankImg, name, text);
        mDialogueProgress += 1;

        gc.mUim->mDialogueUI->mIsRender = true;
    }
    else if (dType == "static_line") {
        SDL_Log("static line update at dialogue");
        json speaker;
        std::string name = "";

        if (JsonHelper::GetString(d, "ent_type") == "npc") {
            json entDb = gc.mObjm->mJsm->mEntDb["items"];
            
            name = JsonHelper::GetString(d, "speaker");
            speaker = entDb[name];
        }
        else if (JsonHelper::GetString(d, "ent_type") == "pawn") {
            json pawnDb = gc.mObjm->mJsm->mPawnDb["items"];
            
            name = JsonHelper::GetString(d, "speaker");
            speaker = pawnDb[name];
        }
        std::string imgPath = JsonHelper::GetString(speaker, "img_path");
        gc.mUim->mDialogueUI->mSpeakerImg->LoadFromFile(imgPath);

        name = JsonHelper::GetString(speaker, "name");

        SDL_Color tc = {0x00, 0xB0, 0x00, 0xFF};
        TTFWord entName = TTFWord(name, tc, System::sFont);

        std::string text = JsonHelper::GetString(d, "text");

        gc.mUim->mDialogueUI->SetUI(gc.mUim->mDialogueUI->mSpeakerImg, entName, text);

        mDialogueProgress += 1;

        gc.mUim->mDialogueUI->mIsRender = true;
    }
    else if (dType == "choice") {
        mIsDialogueEnd = true;
        mDialogueProgress = 0;

        gc.mUim->mDialogueUI->mIsRender = true;
    }
    else if (dType == "end") {
        mDialogueProgress = 0;
        mIsDialogueEnd = true;

        mScProgress += 1;
        mIsScUpdate = true;
        
        gc.mUim->mDialogueUI->mIsRender = false; //렌더링도 꺼야한다.
    }
    else {
        std::string text = "dialogue type not found";
        gc.mUim->mDialogueUI->SetUI(text);
        gc.mUim->mDialogueUI->mIsRender = true;
    }

    gc.mUim->mDialogueUI->mIsRenderUpdate = true;

    mIsDialogueUpdate = false; //플래그 초기화
}

void NGScenario::LoadScenarioData(GameContext& gc)
{
    
    JsonHelper::LoadJsonFile(mData, "data/scenario/main.json");
}

void NGScenario::LoadSubMap(GameContext& gc)
{
    //old
    // SDL_Log("load entities for new game scenario at submap");
    // gc.mObjm->mEntm->AllocPawnOnTable(&gc, "nameless_girl", PawnType::Unique);
    // SDL_Log("entities loaded");

    // gc.mObjm->mEntm->SpawnEntityOnMap(*gc.mObjm, gc.mMapm->mSubMap, gc.mObjm->mEntm->mPawnTable[0], 34);
    // SDL_Log("entities spawned at submap");
}

void NGScenario::LoadOverMap(GameContext& gc)
{
}

void NGScenario::LoadCityMap(GameContext& gc)
{
}

void NGScenario::Update(GameContext& gc)
{
    UpdateScenario(gc);
    UpdateDialogue(gc, mDialogueSection);
}

void DefScenario::LoadScenarioData(GameContext& gc)
{
}

void DefScenario::LoadSubMap(GameContext& gc)
{
}
void DefScenario::LoadOverMap(GameContext& gc)
{
}
void DefScenario::LoadCityMap(GameContext& gc)
{
}

void DefScenario::Update(GameContext& gc)
{
}

ScenarioManager::ScenarioManager(GameContext* gctx)
{
    mCurrentSc = new DefScenario();
    mGctx = gctx;
}

void ScenarioManager::SetCurrentScenario(Scenario *sc, GameContext& gc)
{
    DestroyCurrentScenario();
    mCurrentSc = sc;
    LoadThings(gc);
}

void ScenarioManager::DestroyCurrentScenario()
{
    if (mCurrentSc != nullptr) delete mCurrentSc;
}

void ScenarioManager::PublishCondition(Condition* cond, Submap *submap)
{
    submap->mConds.push_back(cond);
    SDL_Log("[INFO] Condition pushed to submap, condtype: %s", cond->mCondType.c_str());
}

void ScenarioManager::HandleEvent(SDL_Event &e, GameContext& gc, float mouseX, float mouseY)
{

}

void ScenarioManager::Update(GameContext& gc)
{
    mCurrentSc->Update(gc);
}

void ScenarioManager::LoadThings(GameContext& gc)
{
    mCurrentSc->LoadScenarioData(gc);
    mCurrentSc->LoadSubMap(gc);
    mCurrentSc->LoadOverMap(gc);
    mCurrentSc->LoadCityMap(gc);
}

void ScenarioManager::ClearThings(GameContext& gc)
{
}

Map *ScenarioHelper::GetMap(GameContext &gc, std::string where)
{
    Map* map {nullptr};
    if (where == "submap") {
        map = gc.mMapm->mSubMap;
    } 
    else if (where == "overmap") {
        map = gc.mMapm->mOverMap;
    } 
    else if (where == "citymap") {
        map = gc.mMapm->mCityMap;
    }  
    else {
        SDL_Log("get map: cannot find map, param : (where)");
    }

    return map;
}

Condition::Condition(std::string condType, std::vector<std::string>& details, std::vector<GameObject *>& targets, std::vector<CondRestriction>& restricts)
{
    mCondType = condType;
    mDetails = details;
    mTargets = targets;
    mRestricts = restricts;
}

bool Condition::DoesContainDetail(std::string detail)
{
    for (std::string mDetail : mDetails) {
        if (mDetail == detail) return true;
    }

    return false;
}

bool Condition::DoesContainRestriction(CondRestriction rest)
{
    return true;
}

void Condition::Complete()
{
    SDL_Log("[INFO] Submap Condition: complete");
}
