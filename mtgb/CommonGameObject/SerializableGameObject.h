#pragma once
#include <mtgb.h>

namespace mtgb
{
	class SerializableGameObject : public GameObject
	{
	  public:
		SerializableGameObject(EntityId _id);
		~SerializableGameObject();

	  private:
		static unsigned int generateCounter_;
	};
} // namespace mtgb