#include <mtgb.h>
#include "SampleScene.h"
#include "../Source/StageManager.h"
#include "../Source/ResultScene.h"
#include "../Source/SkySphere.h"

#include "../Source/GameOverManager.h"
#include "../Source/RespawnManager.h"

SampleScene::SampleScene()
	: stageID_ { StageID::STAGE_ONE }
{
}

SampleScene::SampleScene(const nlohmann::json& _stageData)
{
	stageData_ = _stageData;
}

SampleScene::~SampleScene() {}

void SampleScene::Initialize()
{
	using namespace mtgb;
	// ステージエディタの編集モードをオフ
	Game::SetEditMode(false);
	// ステージエディタのカメラ作成
	mtgb::Game::System<mtgb::ImGuiEditorCamera>().CreateCamera();

	// BGM再生
	mtgb::Game::System<mtgb::Audio>().Play("PlayScene", true);
	// シーン遷移時、BGM止める
	mtgb::Game::System<mtgb::SceneSystem>().OnMove(
		[]()
		{
			mtgb::Game::System<mtgb::Audio>().Stop("PlayScene");
		}
	);

	Instantiate<mtgb::SkySphere>();
	// プレイシーンで必須のオブジェクトを生成
	Instantiate<GameOverManager>();
	Instantiate<RespawnManager>();

	mtgb::Game::System<ScoreManager>().ResetScore();

	// ステージの読み込み

	mtgb::Game::System<StageManager>().StartStage(stageID_);
	// コンストラクタでデータを受け取った場合はそれを読み込む
	if (stageData_.is_null() == false)
	{
		mtgb::GameObjectGenerator::GenerateFromJson(stageData_);
		mtgb::Time::StabilizeDeltaTime();
	}
	else
	{
		// データを持っていない場合、ステージのIDに該当するデータを取得する
		std::optional<nlohmann::json> json = mtgb::Game::System<StageManager>().GetStageJson(stageID_);
		if (json.has_value())
		{
			mtgb::GameObjectGenerator::GenerateFromJson(json);
			mtgb::Time::StabilizeDeltaTime();
		}
		else
		{
			assert(false && "JSONファイルが見つかりません");
		}
	}
	Game::System<CommandHistoryManager>().ClearAllStack();
}

void SampleScene::UpdateScene()
{
	// Escapeキーを押した場合、リザルトシーンへ強制的に遷移
	if (mtgb::InputQuery::GetKeyDown(KeyCode::ESCAPE))
	{
		mtgb::Game::System<mtgb::SceneSystem>().Move<ResultScene>();
	}
}

void SampleScene::Draw() const {}

void SampleScene::End() {}
