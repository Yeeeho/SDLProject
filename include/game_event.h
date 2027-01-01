#pragma once

class Skill; 
class Entity;
class Map;

enum class EventDetail {
    EnemiesDead, PawnsReturnToOvermap
};

enum class EventTarget {
    Submap, Overmap, Citymap
};

struct GameEventContext {
    public:
    GameEventContext(EventTarget, EventDetail);
    EventTarget mTarget;
    EventDetail mDetail;
};

struct GameContext;
struct SkillContext;

class GameEvent {
    public:
    GameEvent(GameContext* gctx);

    GameContext* mGctx;
};

class MapEvent : public GameEvent {
    public:
    MapEvent(GameContext* gctx);
    MapEvent(GameContext* gctx, GameEventContext* evctx);
    MapEvent(GameContext* gctx, SkillContext* skctx); //생성과 동시에 컨텍스트 설정
    void SetSkillCtx(SkillContext* skctx);
    void Trigger();

    private:
    SkillContext* mSkCtx {nullptr};
    GameEventContext* mGeCtx {nullptr};
};               

class Map; class GameContext;

class EventManager {
    public:
    EventManager(GameContext* gctx);
    
    void DispatchEvent(GameEventContext* gectx);
    bool HandleGameEvent();

    GameContext* mGctx {nullptr};

    std::queue<GameEventContext*> mGeCtxQueue; //이벤트 컨텍스트 큐
};

namespace EventHelper {
};