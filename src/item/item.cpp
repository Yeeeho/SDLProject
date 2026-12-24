#include "pch.h"

#include "item/item.h"
#include "item/item_manager.h"
#include "system/game_json.h"
#include "object_manager.h"

int Item::GetValue()
{
    SDL_Log("get item value: virtual function called");
    return 0;
}


Equipment::Equipment(const ObjectManager& objm, std::string code, EqType et)
{
    mId = ObjectHelper::GetValidIdFrom(objm.mItm->mIdTable, objm.mItm->kMaxItemId);
    mType = ItemType::Equipment;
    mEqType = et;

    ItemHelper ith;
    json* db = ith.GetEqDb(objm.mItm , code);

    json equipmentItems = (*db)["items"];
    json eq;
    //이름이 json파일에 있는지 검사
    if (equipmentItems.contains(code)) {
        //이름이 포함되었음
        eq = equipmentItems[code];
    }
    else {
        //이름이 파일에 없으면 error데이터 할당
        code = "error_equipment";
        eq = equipmentItems[code];
    }

    //데이터 가져오기
    mName = eq["name"].get<std::string>();
    mCode = code;

    mWeight = ith.GetEqWeight(eq);

    mDamage = ith.GetEqDamage(eq);
    mArmor = ith.GetEqArmor(eq);

    mValue = GetValue();
}

void Equipment::Destroy(const ObjectManager &objm)
{
    ObjectHelper::ReturnIdTo(objm.mItm->mIdTable, mId);
}

int Equipment::GetValue()
{
    SDL_Log("get equipment value: still making");
    return 0;
}

Consumable::Consumable(const ObjectManager &objm, std::string code)
{
    ItemHelper ih;
    mId = ObjectHelper::GetValidIdFrom(objm.mItm->mIdTable, objm.mItm->kMaxItemId);
    mType = ItemType::Consumable;
    
    json consumTb = objm.mItm->mConsumItDb["items"];
    
    if (!consumTb.contains(code)) {
        SDL_Log("consumable: item code not found in db");
        code = "error_item";
    }
    
    mCode = code;
    
    json item = consumTb[code];
    mName = item["name"].get<std::string>();
    mValue = GetValue();
    mWeight = ih.GetConsWeight(item);
}

void Consumable::Destroy(const ObjectManager &objm)
{
    ObjectHelper::ReturnIdTo(objm.mItm->mIdTable, mId);
}

int Consumable::GetValue() 
{
    SDL_Log("get consumable value: still making");
    return 0;
}
