#include "stdafx.h"
#include "RegisterGameObjectType.h"
#include "Player.h"
#include "ScoreItem.h"
#include "Goal.h"
#include "GameOverZone.h"
#include "MovingFloor.h"
#include "PatrolChargerEnemy.h"
#include "SeaPlane.h"
#include "CircularSaw.h"
#include "RespawnManager.h"
#include "Button.h"
#include "Slider.h"
#include "RangedAttackEnemy.h"
#include "RotateDamageBar.h"
#include "MovingSaw.h"
#include "BeltConveyor.h"
void mtgb::RegisterGameObjectType(mtgb::IGameObjectRegistrar* _pGameObjectRegistrar)
{
	// ↓コピペ用
	/*
	mtgb::SpawnObjectDesc {
		.category	 = "",
		.displayName = "",
		.tooltip	 = "",
		.typeName	 = ""
	}
	*/
	using namespace mtgb;
	using Options = mtgb::GameObjectRegistrationOptions;
	_pGameObjectRegistrar->Register<MovingFloor>(Options { .spawnDesc { .category	 = "Gimmick",
																		.displayName = "MovingFloor",
																		.tooltip	 = "2点間を移動する床",
																		.typeName	 = "MovingFloor",
																		.priority	 = 9 } });
	_pGameObjectRegistrar->Register<Player>(Options {
		.isUnique = true,
		.editor { .canSpawnFromEditor = false, .canDuplicateFromEditor = false, .canDeleteFromEditor = false },
		.spawnDesc { .category = "", .displayName = "Player", .tooltip = "", .typeName = "Player", .priority = 1 },
	});
	_pGameObjectRegistrar->Register<ScoreItem>(Options {
		.spawnDesc { .category = "", .displayName = "Ruby", .tooltip = "", .typeName = "ScoreItem", .priority = 2 } });
	_pGameObjectRegistrar->Register<Goal>(Options {
		.isUnique = true,
		.editor { .canSpawnFromEditor = false, .canDuplicateFromEditor = false, .canDeleteFromEditor = false },
		.spawnDesc { .category = "", .displayName = "Goal", .tooltip = "", .typeName = "Goal", .priority = 1 } });

	_pGameObjectRegistrar->Register<GameOverZone>(Options {
		.spawnDesc { .category	  = "",
					 .displayName = "DamagePlane",
					 .tooltip	  = "触れたら落下判定となり、ダメージを与えてリスポーンポイントに戻す",
					 .typeName	  = "GameOverZone",
					 .priority	  = 2 } });
	_pGameObjectRegistrar->Register<PatrolChargerEnemy>(Options {
		.spawnDesc { .category	  = "Enemy",
					 .displayName = "Golem",
					 .tooltip	  = "プレイヤーを見つけると突撃してくる敵",
					 .typeName	  = "PatrolChargerEnemy",
					 .priority	  = 7 } });
	_pGameObjectRegistrar->Register<RangedAttackEnemy>(Options { .spawnDesc { .category	   = "Enemy",
																			  .displayName = "Rich",
																			  .tooltip	   = "近づくと球を撃ってくる敵",
																			  .typeName	   = "RangedAttackEnemy",
																			  .priority	   = 7 } });
	_pGameObjectRegistrar->Register<SeaPlane>(Options {
		.isUnique = true,
		.editor { .canSpawnFromEditor = false, .canDuplicateFromEditor = false, .canDeleteFromEditor = false },
		.spawnDesc { .category = "", .displayName = "Sea", .tooltip = "", .typeName = "SeaPlane", .priority = 0 } });
	_pGameObjectRegistrar->Register<CircularSaw>(Options { .spawnDesc { .category	 = "Gimmick",
																		.displayName = "Saw",
																		.tooltip	 = "回転するのこぎり",
																		.typeName	 = "CircularSaw",
																		.priority	 = 8 } });
	_pGameObjectRegistrar->Register<RespawnPoint>(Options { .spawnDesc { .category	  = "",
																		 .displayName = "RespawnPoint",
																		 .tooltip  = "触れると、落下時の復活場所になる",
																		 .typeName = "RespawnPoint",
																		 .priority = 6 } });
	_pGameObjectRegistrar->Register<Button>(Options {
		.editor {
			.canSpawnFromEditor		= false,
			.canDuplicateFromEditor = false,
			.canDeleteFromEditor	= false,
		},
		.spawnDesc { .category = "UI", .displayName = "Button", .tooltip = "", .typeName = "Button" } });
	_pGameObjectRegistrar->Register<Slider>(Options {
		.editor {
			.canSpawnFromEditor		= false,
			.canDuplicateFromEditor = false,
			.canDeleteFromEditor	= false,
		},
		.spawnDesc { .category = "UI", .displayName = "Slider", .tooltip = "", .typeName = "Slider" } });

	_pGameObjectRegistrar->Register<RotateDamageBar>(Options { .spawnDesc { .category	 = "Gimmick",
																			.displayName = "SpikeBar",
																			.tooltip	 = "回転する棘のバー",
																			.typeName	 = "RotateDamageBar" } });

	_pGameObjectRegistrar->Register<MovingSaw>(Options { .spawnDesc { .category	   = "Gimmick",
																	  .displayName = "MovingSaw",
																	  .tooltip	   = "2点間を移動するノコギリ",
																	  .typeName	   = "MovingSaw" } });

	_pGameObjectRegistrar->Register<BeltConveyor>(Options { .spawnDesc { .category	  = "Gimmick",
																		 .displayName = "BeltConveyor",
																		 .tooltip  = "プレイヤーを運ぶベルトコンベア",
																		 .typeName = "BeltConveyor" } });
}
