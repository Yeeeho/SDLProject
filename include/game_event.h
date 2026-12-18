#pragma once

enum class EventDetail {
    EnemiesDead
};

enum class EventTarget {
    Submap, Overmap, Citymap
};

struct GameEventContext {
    public:

    EventTarget mTarget;
    EventDetail mDetail;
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