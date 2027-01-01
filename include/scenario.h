#pragma once

#include <json.hpp>

using json = nlohmann::json;

class GameObject;
struct GameContext;
class Map;
class Submap; class Overmap;
class Entity;
class Item; class ItemManager;
class UIManager;
class ObjectManager;

//맵 객체에 발행하는 조건 리스너 객체
//발행시 원하는 조건을 생성자 파라미터에 입력한다.

enum class CondDetail {
    
};

enum class CondRestriction {
    CannotEscape
};

const std::unordered_map<std::string, CondRestriction> COND_RESTRICTION_MAP = {
    {"cannot_escape", CondRestriction::CannotEscape}
};

class Condition {
    public:
    //만족되는 조건을 필드로 가지고 있고 업데이트에서 검사하며, 만약 모든 조건이 충족되면
    //제한을 제거하고 시나리오를 업데이트한다.
    //업데이트는 맵 객체가 하고 컨디션 객체는 데이터만 가지고 있는다.

    //이 객체가 맵에 발행되는 순간 제약도 동시에 유효하며, 조건이 만족될때까지 제약은 유지된다.
    Condition(std::string condtype, std::vector<std::string>& details, std::vector<GameObject*>& targets, std::vector<CondRestriction>& restricts);

    bool DoesContainDetail(std::string detail);
    bool DoesContainRestriction(CondRestriction);
    void Complete();

    //조건 정보
    std::string mCondType {""}; //조건 타입
    std::vector<std::string> mDetails; //조건 세부 목록

    //제한이 해결되기 위한 조건들을 나열할 필드
    bool mIsTargetAll {false}; //타겟 전부가 목표인가
    std::vector<GameObject*> mTargets; //타겟목록

    //실제로 맵에 적용되는 제약들을 나열할 필드
    std::vector<CondRestriction> mRestricts; //제약목록
};

//디폴트 시나리오.
class Scenario {
    public:
    Scenario() = default;
    virtual ~Scenario() = default;
    //json 데이터
    json mData;
    json mDialogue;
    json mDialogueSection;

    //맵에 정보 로드
    virtual void LoadScenarioData(GameContext& gc);
    virtual void LoadSubMap(GameContext& gc);
    virtual void LoadOverMap(GameContext& gc);
    virtual void LoadCityMap(GameContext& gc);

    virtual void Update(GameContext& gc);

    //스폰관련
    void StaticSpawn(GameContext* gctx, Map* map, json& items);
    
    void SpawnTeam(GameContext* gctx, Overmap* map, json& teamdata);
    void SpawnEntity(GameContext* gctx, Map* map, json entdata);
    void SpawnItem(GameContext* gctx, Map* map, json itemdata);

    //비 가상함수들
    //시나리오 진행 업데이트
    void UpdateScenario(GameContext& gc);
    void UtilityUpdate(GameContext* gc, json& section);
    bool mIsScUpdate {true};
    int mScProgress {0};

    //공용 대화 업데이트 메서드
    void UpdateDialogue(GameContext& gc, json d);
    int mDialogueProgress {0};
    bool mIsDialogueUpdate {false};
    bool mIsDialogueEnd {true}; //하나의 대화 객체가 끝났을때, 기본값 건들지 말것
};

class DefScenario : public Scenario {
    public:

    void LoadScenarioData(GameContext& gc);
    void LoadSubMap(GameContext& gc) override;
    void LoadOverMap(GameContext& gc) override;
    void LoadCityMap(GameContext& gc) override;

    void Update(GameContext& gc) override;

};

class NGScenario : public Scenario {
    public:
    
    void LoadScenarioData(GameContext& gc) override;
    void LoadSubMap(GameContext& gc) override;
    void LoadOverMap(GameContext& gc) override;
    void LoadCityMap(GameContext& gc) override;

    void Update(GameContext& gc) override;
    
    private:
};

class ScenarioManager {
    public:
    ScenarioManager(GameContext* gctx);

    //현재 시나리오 설정
    void SetCurrentScenario(Scenario* sc, GameContext& gc);
    void DestroyCurrentScenario();

    void PublishCondition (Condition* cond, Submap* submap);

    //이벤트 핸들랑
    void HandleEvent(SDL_Event& e, GameContext& gc, float mouseX, float mouseY);
    //업데이트
    void Update(GameContext& gc);

    void LoadThings(GameContext& gc); //상태가 바뀔 때 한번 로드됨
    void ClearThings(GameContext& gc);

    GameContext* mGctx {nullptr};
    Scenario* mCurrentSc {nullptr};

    private:
    Scenario* mNextSc {nullptr};
};

class ScenarioHelper {
    public:
    Map* GetMap(GameContext& gc, std::string where);
};