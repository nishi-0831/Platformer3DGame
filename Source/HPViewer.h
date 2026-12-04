#pragma once
#include <mtgb.h>
#include <vector>

namespace mtgb
{
	/// <summary>
	/// プレイヤーのHPを表示するゲームオブジェクト
	/// </summary>
	class HPViewer : public GameObject
	{
	  public:
		HPViewer(EntityId _id, int _hpCount);
		~HPViewer();

		void Update() override;

		void TakeDamage(int _damage);

	  private:
		std::vector<ImageRenderer*> pHpImages_;
		// HP画像の座標
		Vector2F pos_;
		// HP画像のサイズ
		Vector2F size_;
		// HP画像の配置間隔
		float hpImageinterval_;
	};
} // namespace mtgb