#pragma once
#include "Command.h"
#include "Core/Component/IComponentMemento.h"
#include "Core/Entity.h"
#include "Core/Component/ComponentFactory.h"
#include <typeindex>
#include <functional>
#include <vector>
#include "Core/GameObject/GameObject.h"
#include "Core/GameObject/GameObjectFactory.h"
#include <nlohmann/json.hpp>

namespace mtgb
{
	class GameObjectCreateCommand : public Command
	{
	  public:
		GameObjectCreateCommand(const GameObjectFactory& _gameObjectFactory, std::string_view _gameObjectClassName);
		GameObjectCreateCommand(
			const GameObjectFactory& _gameObjectFactory,
			std::string_view _gameObjectClassName,
			const nlohmann::json& _json
		);

		void Execute() override;
		void Undo() override;
		void Redo() override;

		std::string Name() const override;
		EntityId GetCommandTargetEntityId() const;

	  private:
		const GameObjectFactory& gameObjectFactory_;
		bool TryCreateGameObject();
		void Deserialize(GameObject* _obj);
		EntityId entityId_;
		std::string gameObjectName_;
		std::string gameObjectClassName_;
		nlohmann::json json_;
	};
} // namespace mtgb