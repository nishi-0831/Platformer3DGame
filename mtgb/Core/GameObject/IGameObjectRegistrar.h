#pragma once

#include <functional>
#include <string_view>
#include "Core/GameObject/GameObject.h"
#include <type_traits>
#include "GameObjectTypeRegistry.h"

namespace mtgb
{
	using CreateFunc = std::function<GameObject*(EntityId)>;
	class IGameObjectRegistrar
	{
	  public:
		virtual ~IGameObjectRegistrar() = default;

		template <typename T> void Register(const SpawnObjectDesc& _desc, bool _isUnique = false)
		{
			Game::System<GameObjectTypeRegistry>().Register<T>(_desc);
			RegisterFactory(
				_desc.typeName,
				[](EntityId _id) -> GameObject*
				{
					return GameObject::InstantiateWithEntityId<T>(_id);
				},
				_isUnique
			);
		}

	  private:
		virtual void RegisterFactory(std::string_view, const CreateFunc& _creator, bool _isUnique) = 0;
	};

} // namespace mtgb