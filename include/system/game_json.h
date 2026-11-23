#pragma once

#include <json.hpp>

using json = nlohmann::json;

//Json 객체 관리하는 클래스
class JsonManager {
    public:
    JsonManager() = default;

    //데이터베이스
    json mEntDb;
    json mPawnDb;
};

namespace JsonHelper {
    //json 파일에서 json 객체로 파싱
    bool LoadJsonFile(json& j, std::string path);
    bool LoadJsonFiles(json& j, std::string dir);

    //데이터 가져오는 메서드
    void SDLLogErrorMsg(json& data, std::string datatype, std::string what);
    std::string GetDataType(json& data); //타입 확인

    //정보 가져오기
    std::string GetString(json& data, std::string what);
    json GetJson(json& data, std::string what);
    int GetInt(json& data, std::string what);
    bool GetBool(json& data, std::string what);
};