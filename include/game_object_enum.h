#pragma once

#include <unordered_map>

//게임오브젝트 사이에 공유할수 있는 이넘클래스들을 모아놨다

enum class Demeanor {
    Unknown, Neutral, Friendly, Hostile
};

const std::unordered_map<std::string, Demeanor> DEMEANOR_MAP = {
    {"neutral", Demeanor::Neutral}, {"friendly", Demeanor::Friendly},
    {"hostile", Demeanor::Hostile}, {"unknown", Demeanor::Unknown}
};
