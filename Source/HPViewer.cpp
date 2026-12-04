#include "stdafx.h"
#include "HPViewer.h"
#include <format>
mtgb::HPViewer::HPViewer(EntityId _id, int _hpCount)
	: GameObject(_id)
{
	for (int i = 0; i < _hpCount; i++)
	{
		// ゲームオブジェクト名
		std::string name	 = std::format("HP ({})", i);
		GameObject* pHpImage = new GameObject(GameObjectBuilder().SetPosition({ 0, 0, 0 }).SetName(name).Build());
		// ステージエディタから編集不可にする
		pHpImage->status_.BeginEdit().Off(GameObject::Status::isInspectable);
		Game::System<SceneSystem>().GetActiveScene()->RegisterGameObject(pHpImage);

		// 画像読み込み
		ImageRenderer& imageRenderer = ImageRenderer::Get(pHpImage->GetEntityId());
		imageRenderer.handle_		 = Image::Load("Image/Heart.png");

		// HP画像を管理する配列にプッシュ
		pHpImages_.push_back(&imageRenderer);
	}
	pos_  = Vector2F(9, 7);
	size_ = Vector2F(30, 30);
	hpImageinterval_ = 5.0f;
}

mtgb::HPViewer::~HPViewer() {}

void mtgb::HPViewer::Update()
{
	for (int i = 0; i < pHpImages_.size(); i++)
	{
		ImageRenderer* pImageRenderer = pHpImages_[i];
		Vector2F pos				  = { pos_.x + (size_.x + hpImageinterval_) * i, pos_.y };
		pImageRenderer->drawRect_	  = RectF(pos, size_);
	}
}

void mtgb::HPViewer::TakeDamage(int _damage)
{
	if (_damage <= 0)
	{
		return;
	}

	while (_damage > 0)
	{
		if (pHpImages_.empty())
		{
			break;
		}
		ImageRenderer* pImageRenderer = pHpImages_.back();
		EntityId id					  = pImageRenderer->GetEntityId();
		FindGameObject(id)->DestroyMe();
		pHpImages_.pop_back();

		_damage--;
	}
}
