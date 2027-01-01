#pragma once

#include <string>
#include <unordered_map>

#include <SDL3/SDL.h>

class Util {
    public:
    static Uint32 CallBack(void* param, SDL_TimerID timerID, Uint32 interval);
    
    int ClampLine(int min, int max, int x, int w);
};

template<typename T>
T StringTo(
    const std::unordered_map<std::string, T>& map,
    std::string str, T defValue
) {
    auto it = map.find(str);

    if (it == map.end()) {
        SDL_Log("[ERROR] String To Template: cannot find key value in the map, param: %s", str.c_str());
        return defValue;
    }

    return it->second;
}