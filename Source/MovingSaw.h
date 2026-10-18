#pragma once
#include "Saw.h"

namespace mtgb
{
	class MovingSaw : public Saw
	{
	  public:
		MovingSaw(EntityId _id);
		~MovingSaw();

		void Update() override;
		void ShowImGui() override;

	  private:
		Interpolator* pInterpolator_;
		static unsigned int generateCounter_;
	};
} // namespace mtgb