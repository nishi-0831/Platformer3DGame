#pragma once
#include "cmtgb.h"
#include <list>
#include "nlohmann/json.hpp"
#include "Handlers.h"
#include "Core/EntityManager.h"
#include <string>
#include <vector>
#include <type_traits>
#include "GameObject/GameObjectTag.h"
namespace mtgb
{
	using EntityId = int64_t;

	class GameObject;

	class GameScene
	{
	  public:
		GameScene();
		virtual ~GameScene();

		template <typename GameObjectT, typename... Args> GameObjectT* Instantiate(Args&&... _args);
		template <typename GameObjectT, typename... Args>
		GameObjectT* InstantiateWithEntityId(EntityId _id, Args&&... _args);
		/// <summary>
		/// ゲームオブジェクトをシーンに登録する。
		/// 既に登録されている場合は再度の登録はしない
		/// TODO: 手動の場合、登録し忘れが発生する恐れがある。自動にすべき
		/// </summary>
		/// <param name="_pGameObject">登録するゲームオブジェクト</param>
		void RegisterGameObject(GameObject* _pGameObject);

		/// <summary>
		/// カメラオブジェクトとして登録する
		/// </summary>
		/// <param name="_pGameObject">登録するゲームオブジェクトのポインタ</param>
		/// <returns>登録されたカメラハンドル</returns>
		CameraHandleInScene RegisterCameraGameObject(GameObject* _pGameObject) const;

		/// <summary>
		/// 引数と名前が最初に一致したゲームオブジェクトを返す
		/// </summary>
		/// <param name="_name">探すゲームオブジェクトの名前</param>
		/// <returns>一致する名前のゲームオブジェクトのポインタ、一致したのが存在しない場合はnullptr</returns>
		GameObject* GetGameObject(std::string_view _name) const;

		/// <summary>
		/// 引数とタグが最初に一致したゲームオブジェクトを返す
		/// </summary>
		/// <param name="_name">探すゲームオブジェクトのタグ</param>
		/// <returns>一致するタグのゲームオブジェクトのポインタ、一致したのが存在しない場合はnullptr</returns>
		GameObject* GetGameObject(GameObjectTag _tag) const;
		void GetGameObjects(std::string_view _name, std::vector<GameObject*>* _pFoundGameObjects) const;
		void GetGameObjects(GameObjectTag _tag, std::vector<GameObject*>* _pFoundGameObjects) const;
		void GetAllGameObjects(std::list<GameObject*>* _gameObjects);
		/// <summary>
		/// テンプレートパラメータでオブジェクトを取得
		/// </summary>
		/// <typeparam name="T"></typeparam>
		/// <returns>存在していない、GameObjectを継承していないならnullptr</returns>
		template <typename T> T* GetGameObject() const;
		/// <summary>
		/// テンプレートパラメータでオブジェクト配列を取得
		/// </summary>
		/// <typeparam name="T"></typeparam>
		/// <param name="_pFoundGameObjects"></param>
		template <typename T> void GetGameObjects(std::vector<T*>* _pFoundGameObjects) const;

		/// <summary>
		/// EntityIdでオブジェクトを取得
		/// </summary>
		/// <param name="_entityId"></param>
		/// <returns>存在しないならnullptr</returns>
		GameObject* GetGameObject(EntityId _entityId) const;
		/// <summary>
		/// 指定されたEntityIdのオブジェクトを破棄対象として予約
		/// </summary>
		/// <param name="_entityId"></param>
		void MarkGameObjectPendingDestroy(EntityId _entityId);

		/// <summary>
		/// シーン内のゲームオブジェクトをすべてシリアライズする
		/// </summary>
		/// <returns>シリアライズしたデータ</returns>
		nlohmann::json SerializeGameObjects() const;
		/// <summary>
		/// 破棄対象として予約されたオブジェクトを削除する
		/// </summary>
		void DestroyMarkedGameObjects();
		virtual void Initialize();
		void Update();
		virtual void Draw() const;
		virtual void End();

		virtual void UpdateScene();
		void OnPreDrawGameObjects();

	  private:
		std::list<GameObject*> pGameObjects_; // シーンに登場するゲームオブジェクト
	};

	template <class GameObjectT, typename... Args> inline GameObjectT* GameScene::Instantiate(Args&&... _args)
	{
		EntityId createdId = Game::System<EntityManager>().CreateEntity();
		return InstantiateWithEntityId<GameObjectT>(createdId, std::forward<Args>(_args)...);
	}
	template <typename GameObjectT, typename... Args>
	inline GameObjectT* GameScene::InstantiateWithEntityId(EntityId _id, Args&&... _args)
	{
		// 基底クラスがGameObjectであるか
		static_assert(
			std::is_base_of<GameObject, GameObjectT>().value &&
			"GameObjectクラスを継承していないクラスはインスタンスできません。"
		);

		GameObjectT* pInstance { new GameObjectT { _id, std::forward<Args>(_args)... } };

		pGameObjects_.push_back(pInstance);

		return pInstance;
	}
	template <typename T> inline T* GameScene::GetGameObject() const
	{
		// 基底クラスがGameObjectであるか
		if (std::is_base_of<GameObject, std::remove_cvref_t<T>>().value == false)
		{
			return nullptr;
		}

		for (GameObject* obj : pGameObjects_)
		{
			T* instance = dynamic_cast<T*>(obj);

			if (instance)
			{
				return instance;
			}
		}
		return nullptr;
	}
	template <typename T> inline void GameScene::GetGameObjects(std::vector<T*>* _pFoundGameObjects) const
	{
		_pFoundGameObjects->clear();

		// 基底クラスがGameObjectであるか
		if (std::is_base_of<GameObject, std::remove_cvref_t<T>>().value == false)
		{
			return;
		}

		for (GameObject* obj : pGameObjects_)
		{
			T* instance = dynamic_cast<T*>(obj);

			if (instance)
			{
				_pFoundGameObjects->push_back(instance);
			}
		}
	}
} // namespace mtgb
