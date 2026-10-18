#include "stdafx.h"
#include "DeleteGameObjectCommand.h"
#include "Core/SceneSystem.h"
#include "Core/EntityManager.h"

mtgb::DeleteGameObjectCommand::DeleteGameObjectCommand(
	std::span<EntityId> _entityIds,
	const GameObjectFactory& _gameObjectFactory
)
	: gameObjectFactory_ { _gameObjectFactory }
{
	// ゲームオブジェクトごとにスナップショットを作成する
	for (EntityId id : _entityIds)
	{
		// IDに該当するGameObject取得
		GameObject* pGameObj = Game::System<SceneSystem>().GetActiveScene()->GetGameObject(id);
		if (pGameObj == nullptr)
			continue;

		// Undo/Redoに使うスナップショット作成
		GameObjectSnapshot snapshot { .entityId		  = id,
									  .name			  = pGameObj->GetName(),
									  .typeName		  = pGameObj->GetClassTypeName(),
									  .propertiesJson = pGameObj->SerializeProperties() };

		// EntityIdに割り当てられているコンポーネントプールを取得
		std::optional<std::vector<std::type_index>> cpTypes =
			Game::System<ComponentRegistry>().GetComponentPoolTypes(id);
		if (cpTypes.has_value() == false)
			return;

		// コンポーネントごとのメメントを作成
		for (std::type_index cpType : cpTypes.value())
		{
			// コンポーネントプールのインターフェース取得
			IComponentPool* pComponentPool = Game::GetCP(cpType);
			if (pComponentPool == nullptr)
				continue;

			// メメントを作成
			IComponentMemento* pMemento = pComponentPool->SaveToMemento(id);
			if (pMemento == nullptr)
				continue;

			// 作成したメメントを格納
			snapshot.mementos.push_back(pMemento);
		}

		// 作成したスナップショットを格納
		snapshots_.push_back(snapshot);
	}
}

mtgb::DeleteGameObjectCommand::~DeleteGameObjectCommand()
{
	// メメントを破棄
	for (auto& snapshot : snapshots_)
	{
		for (IComponentMemento* memento : snapshot.mementos)
		{
			SAFE_DELETE(memento);
		}
	}
}

void mtgb::DeleteGameObjectCommand::Execute()
{
	// ゲームオブジェクトの破棄申請
	for (const auto& snapshot : snapshots_)
	{
		Game::System<SceneSystem>().GetActiveScene()->MarkGameObjectPendingDestroy(snapshot.entityId);
	}
}

void mtgb::DeleteGameObjectCommand::Undo()
{
	// ゲームオブジェクトを再生成して、データを復元
	for (const auto& snapshot : snapshots_)
	{
		// 削除前のIDを指定して生成
		GameObject* pGameObj = gameObjectFactory_.CreateWithEntityId(snapshot.typeName, snapshot.entityId);

		// 生成に失敗していた場合
		if (pGameObj == nullptr)
			continue;
		// 名前、ゲームオブジェクト派生クラスのメンバ変数復元
		pGameObj->SetName(snapshot.name);
		pGameObj->DeserializeProperties(snapshot.propertiesJson);
		// コンポーネントの復元
		for (IComponentMemento* pMemento : snapshot.mementos)
		{
			Game::GetComponentFactory().AddComponentFromMemento(*pMemento);
		}
	}
}

std::string mtgb::DeleteGameObjectCommand::Name() const
{
	std::string str = "Delete->\n";
	for (auto& snapshots : snapshots_)
	{
		str += std::to_string(snapshots.entityId) + "\n";
	}
	return str;
}