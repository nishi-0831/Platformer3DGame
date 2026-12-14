#include "Light.h"

namespace
{
	mtgb::Vector4 lightDir { 0, -0.2, 0.3, 0 };
}

Vector4 mtgb::Light::GetDir()
{
	return lightDir;
}

void mtgb::Light::SetDir(const Vector4& _dir) 
{
	lightDir = _dir;
}
