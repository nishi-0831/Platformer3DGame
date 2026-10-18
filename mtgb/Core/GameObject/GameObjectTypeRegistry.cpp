#include "stdafx.h"
#include "GameObjectTypeRegistry.h"

namespace
{
	/// <summary>
	/// 指定された名前のゲームオブジェクトが存在しなかった場合のデフォルト値
	/// </summary>
	const mtgb::SpawnObjectDesc DEFAULT_OBJ_DESC { .category	= "",
												   .displayName = "unregistered object",
												   .tooltip		= "",
												   .typeName	= DEFAULT_GAMEOBJECT_NAME };
	const mtgb::GameObjectRegistrationOptions DEFAULT_OBJ_OPTION {
		.isUnique  = false,
		.editor	   = { .canSpawnFromEditor = true, .canDuplicateFromEditor = true, .canDeleteFromEditor = true },
		.spawnDesc = DEFAULT_OBJ_DESC
	};
} // namespace

void mtgb::GameObjectTypeRegistry::Initialize() {}

void mtgb::GameObjectTypeRegistry::Update() {}

std::string mtgb::GameObjectTypeRegistry::GetNameFromType(std::type_index _typeIndex) const
{
	auto itr = typeToOptionsIdx_.find(_typeIndex);
	if (itr == typeToOptionsIdx_.end())
		return "Unknown";
	return gameObjectRegistrationOptions_[itr->second].spawnDesc.typeName;
}

const GameObjectRegistrationOptions& mtgb::GameObjectTypeRegistry::GetGameObjectRegistrationOption(
	std::string_view _typeName
) const
{
	auto typeItr = nameToType_.find(_typeName);
	if (typeItr == nameToType_.end())
		return DEFAULT_OBJ_OPTION;

	auto descItr = typeToOptionsIdx_.find(typeItr->second);
	if (descItr == typeToOptionsIdx_.end())
		return DEFAULT_OBJ_OPTION;

	return gameObjectRegistrationOptions_[descItr->second];
}

std::vector<std::string> mtgb::GameObjectTypeRegistry::GetRegisteredNames() const
{
	std::vector<std::string> names;
	names.reserve(nameToType_.size());
	for (const auto& keyValue : nameToType_)
	{
		names.emplace_back(keyValue.first);
	}

	std::sort(names.begin(), names.end());

	return names;
}

std::span<const GameObjectRegistrationOptions> mtgb::GameObjectTypeRegistry::GetGameObjectRegistrationOptions() const
{
	return gameObjectRegistrationOptions_;
}

std::vector<size_t> mtgb::GameObjectTypeRegistry::GetObjectPriorityOrder() const
{
	std::vector<size_t> order;
	for (auto [priority, idx] : priorityOrder_)
	{
		order.push_back(idx);
	}
	return order;
}

bool mtgb::GameObjectTypeRegistry::IsRegistered(std::string_view _typeName)
{
	return nameToType_.contains(_typeName);
}
