#pragma once

#include <json.hpp>
#include <array>
#include <queue>
#include <string>

#include "game_object.h"
#include "math.h"

//전방 선언
struct GameContext;
class AIManager;
class Entity;
class Map; class Grid;
class Pawn;
class UIManager;
class ObjectManager;
class Texture;

class AI;
class Item;
class Equipment;
enum class PawnType;
enum class EqType;
class Skill; 
enum class SkillCode;
class Npc;

using json = nlohmann::json;

enum class EntitySetting {
    MaxEnt = 128, MaxPawn = 64,
};

class EntityManager {
    public:
    EntityManager(GameContext* gc);
    GameContext* mGc {nullptr};

    void KillEntityOnMap(GameContext& gc, Map* map, Entity* ent);

    //엔티티 아이디 관리

    //엔티티 할당 관리
    //npc
    Npc* AllocNpcOnTable(GameContext* gctx, std::string code, int entId, int xMapPos, int yMapPos);
    Npc* AllocNpcOnTable(GameContext* gctx, std::string code, int xMapPos, int yMapPos);
    void AllocNpcOnTable(GameContext* gctx, Grid* grid, int tileId, std::string code);
    //pawn
    Pawn* AllocPawnOnTable(GameContext* gctx, std::string code, PawnType pType);
    Pawn* AllocPawnOnTable(GameContext* gctx, std::string code, int pawnId, PawnType pType);
    
    //엔티티 할당 해제 함수
    void DeallocEntityOnTable(GameContext* gctx, int id);
    void DeallocPawnOnTable(GameContext* gctx, int id);

    //맵 상호작용
    void SpawnEntityOnMap(ObjectManager& objm, Map* map, Entity* ent);
    void SpawnEntityOnMap(ObjectManager& objm, Map* map, Entity* ent, int tileId);
    void DespawnEntity(ObjectManager& objm, Map* map, Entity* ent);
    
    //아이템 상호작용
    bool PickUpItemFromMap(GameContext& gc, int tileId, int itemId, Pawn* p);
    bool PickUpItem(GameContext& gc, Pawn* p, Item* item);
    bool EraseFromInv(Pawn* p, int itemId);
    void DropItem();
    bool EquipItem(GameContext& gc, Pawn* p, Equipment* eq); //ui동작까지 포함하는 메서드
    bool EquipItem(GameContext* gctx, Entity* ent, Equipment* eq); //상위 오브젝트용 장비 메서드. ui 동작이 포함되어있지 않음.
    bool UnequipItem(GameContext& gc, Pawn* p, int itemId);

    //업데이트
    void Update(ObjectManager& objm);
    //이벤트 핸들링
    void HandleEvent(SDL_Event& e, GameContext& gc, Map* map, float mouseX, float mouseY);
    void HandleEntityEvent(SDL_Event& e, GameContext& gc, Map* map, Entity* ent, float mx, float my);
    bool mCanHandleEvent {true};

    void FocusEntity(GameContext& gc, Map* map, Entity* ent); //엔티티를 포커스로 설정함.

    //렌더링
    void RenderEntities(Map* map);
    void RenderEntity(Entity* ent, Map* map);

    //아이디 관리
    std::vector<int> mPawnIdTable;
    std::vector<int> mNpcIdTable; 

    AIManager* mAim {nullptr};
    AI* mEntAI {nullptr};
    
    Npc* mEntTable[static_cast<int>(EntitySetting::MaxEnt)];
    Pawn* mPawnTable[static_cast<int>(EntitySetting::MaxPawn)];
    
    Entity* mPrevFocusedEnt {nullptr};
    Entity* mFocusedEnt {nullptr};
    Pawn* mFocusedPc {nullptr};

    Uint64 mTick {0};
    Uint64 mMaxMs {500};
};

enum class Demeanor {
    Neutral, Hostile, Friendly
};

struct BodyPart {
    public:
    int mCount {0};
    int mStatus {0}; //타입 바꿔야한다. 지금은 임시
};

class Entity : public GameObject {
    public:
    Entity() = default;
    Entity(std::string name, int id);

    //스킬 관련
    bool LearnSkill(GameContext* gctx, std::string skillCode);
    bool UnlearnSkill(GameContext* gctx, Skill* skill);
    Skill* GetRandomSkill(GameContext* gctx, std::string type); //특정 타입의 스킬 중 하나를 임의로 골라 반환하는 함수

    //식별 정보
    std::string mName {""}; //이름
    std::string mCode {""}; //데이터베이스 식별용 문자열
    Demeanor mDemeanor {Demeanor::Neutral}; //태도 (적대적, 중립..)

    int mId;
    int mTeamId {-1}; //소속된 팀 아이디. -1이라면 소속 팀이 없는것이다.
    bool mIsPawn {false};

    //맵 관련 
    bool mIsOnMap {false}; //맵에 있나?
    int mTileId {-1}; //지금 서있는 타일 id
    int mMapX {-1}; //실제 좌표
    int mMapY {-1};
    int mXspeed {0};
    int mYspeed {0};

    //부위 정보
    BodyPart mHead = {0, 0};
    BodyPart mTorso = {0, 0};
    BodyPart mLower = {0, 0};
    BodyPart mHand = {0, 0};
    BodyPart mFoot = {0, 0};

    //범용 스탯
    int mStr {0};
    int mEnd {0};
    int mDex {0};
    int mPer {0};
    int mAgi {0};
    int mWil {0};
    int mInt {0};
    int mSpd {0};

    //전투 스탯, 최대 스탯(체력 등)은 범용 스탯에 따라 결정되며, 뭐 헬퍼 함수 등으로 그때그때 구하게 한다.
    int mCurHp {0}; //현재 체력.
    int mCurSp {0}; //현재 지구력
    int mCurAp {0}; //현재 행동력
    
    float mWeight {0.f}; //엔티티 무게. kg단위 참고
    
    //패시브 플래그

    //알고 있는 기술들
    std::vector<Skill*> mSkills;

    std::multimap<EqType, Equipment*> mEqs; //실제로 장비한 장비들 컨테이너
    //여행용 스탯
    //턴당 요구 보급품량 << 헬퍼에서 연산
};

enum class PawnType {
    Null, Unique, Procedural
};

struct SkillContext;

class Npc : public Entity {
    public:
    Npc(std::string name, int id);

    //스킬 관련
    void ClearSkCtxQueue();

    void LoadFromData(GameContext* gctx, json& npcData);

    std::queue<SkillContext*> mSkillCtxQueue;

    int mReservedTid {0};
};

class Pawn : public Entity {
    public:
    Pawn(const ObjectManager& objm, std::string name, PawnType pType, int id);

    void LoadFromData(GameContext* gctx, json& pawnData);

    PawnType mType;

    std::map<int, Item*> mInventory; //int: item id

    std::vector<std::string> mQuickSkills;
};

//스탯 관련 연산을 보조
namespace StatHelper {
    void InitMaxStat(Entity* ent);
    int GetMaxHp(Entity* ent); //최대체력을 계산한다.
    int GetMaxSp(Entity* ent); //최대 sp를 계산한다.
    int GetMaxAp(Entity* ent); //최대 ap를 계산한다.
    
    //무게 계산
    float GetTotalWeight(Entity* ent);
    int GetMediumWeightLimit(Entity* ent); //페널티가 없는 무게 상한을 계산한다.
    int GetMaxWeightLimit(Entity* ent); //최대 무게 상한을 계산한다.
    //이동력 계산
    int GetApPerTileMove(Entity* ent); //타일당 표준 이동력을 계산한다.
    //캐릭터 최종 방어력 계산
    int GetTotalArmor(Entity* ent);
    //캐릭터 회복 수치 계산
    int GetHpRegen(Entity* ent);
    int GetSpRegen(Entity* ent);
    int GetApRegen(Entity* ent);
};

//엔티티용 유틸리티 클래스
namespace EntityHelper {
    SDL_Color GetDemeanorColor(Entity* ent);
    SDL_Color GetRDemeanorColor(Entity* ent);

    Equipment* GetEquipment(Pawn* p, int itemId);

    void SetSkill(GameContext* gc, Entity* ent, std::string skillCode);
};
