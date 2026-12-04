#include "GameObjectCreateCommand.h"
#include "Core/SceneSystem.h"
#include "Core/EntityManager.h"
#include "EventManager.h"
#include "Editor/GameObjectSelectionEvent.h"
#include "Core/GameObject/GameObjectTypeRegistry.h"
mtgb::GameObjectCreateCommand::GameObjectCreateCommand(
	const GameObjectFactory& _gameObjectFactory,
	std::string_view _gameObjectClassName
)
	: gameObjectFactory_ { _gameObjectFactory }
	, gameObjectClassName_ { _gameObjectClassName }
	, entityId_ { INVALID_ENTITY }
	, json_ {}
{
}

mtgb::GameObjectCreateCommand::GameObjectCreateCommand(
	const GameObjectFactory& _gameObjectFactory,
	std::string_view _gameObjectClassName,
	const nlohmann::json& _json
)
	: gameObjectFactory_ { _gameObjectFactory }
	, gameObjectClassName_ { _gameObjectClassName }
	, entityId_ { INVALID_ENTITY }
	// MEMO: 意図的に括弧()を使っている。
	// 波括弧による初期化(Uniform Initialization)だと
	// std::initializer_listを受け取るコンストラクタが呼ばれてしまい、jsonがarrayに変換されてしまう。
	, json_(_json)
{
}

void mtgb::GameObjectCreateCommand::Execute()
{
	if (TryCreateGameObject())
	{
		Game::System<EventManager>().GetEvent<GameObjectCreatedEvent>().Invoke({ .entityId = entityId_ });
	}
}

void mtgb::GameObjectCreateCommand::Undo()
{
	Game::System<SceneSystem>().GetActiveScene()->MarkGameObjectPendingDestroy(entityId_);
	Game::System<EntityManager>().DecrementCounter();
}

void mtgb::GameObjectCreateCommand::Redo()
{
	TryCreateGameObject();
}

std::string mtgb::GameObjectCreateCommand::Name() const
{
	return std::string("TryCreateGameObject:") + gameObjectName_;
}

mtgb::EntityId mtgb::GameObjectCreateCommand::GetCommandTargetEntityId() const
{
	return entityId_;
}

bool mtgb::GameObjectCreateCommand::TryCreateGameObject()
{
	GameObject* obj	   = gameObjectFactory_.Create(gameObjectClassName_);
	const auto& option = Game::System<GameObjectTypeRegistry>().GetGameObjectRegistrationOption(gameObjectClassName_);

	if (obj == nullptr)
		return false;

	entityId_ = obj->GetEntityId();
	obj->status_.BeginEdit()
		.Set(GameObject::Status::cannotDeleteFromEditor, !(option.editor.canDeleteFromEditor))
		.Set(GameObject::Status::cannotDuplicateFromEditor, !(option.editor.canDuplicateFromEditor));

	if (json_.is_null() || json_.empty())
	{
		gameObjectName_ = obj->GetName();
	}
	else
	{
		Deserialize(obj);
	}
	return true;
}

void mtgb::GameObjectCreateCommand::Deserialize(GameObject* _obj)
{
	_obj->DeserializeProperties(json_);
}
