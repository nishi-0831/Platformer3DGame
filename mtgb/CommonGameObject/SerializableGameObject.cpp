#include "SerializableGameObject.h"
#include <format>

unsigned int mtgb::SerializableGameObject::generateCounter_ { 0 };

mtgb::SerializableGameObject::SerializableGameObject(EntityId _id)
	: GameObject(_id)
{
	// 型情報に登録された名前を取得
	std::string typeName = Game::System<GameObjectTypeRegistry>().GetNameFromType(typeid(SerializableGameObject));
	name_				 = std::format("{} ({})", typeName, generateCounter_++);
}

mtgb::SerializableGameObject::~SerializableGameObject() {}