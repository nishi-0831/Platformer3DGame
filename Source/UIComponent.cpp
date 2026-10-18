#include "UIComponent.h"
#include "Panel.h"
UIComponent::UIComponent(EntityId _id)
	: GameObject(_id)
	, isSelected_ { false }
	, pPanel_ { nullptr }
{
	status_.BeginEdit().Off(GameObject::Status::isInspectable);
}

UIComponent::~UIComponent()
{
	if (pPanel_)
	{
		pPanel_->RemoveUIComponent(this);
	}
}

void UIComponent::SetPanel(Panel* _pPanel)
{
	pPanel_ = _pPanel;
}
