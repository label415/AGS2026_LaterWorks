#include "pch.h"
#include "UIBase.h"

UIBase::UIBase(int img, Vector2F pos, Vector2F size)
	: handle_(img)
	, pos_(pos)
	, size_(size)
	, active_(true)
	, collider_(nullptr)
{
}

void UIBase::Release(void)
{
	collider_.reset();
}

void UIBase::SetCollider(std::unique_ptr<ColliderBase2D> collider)
{
	collider_ = std::move(collider);
}

bool UIBase::Contains(const Vector2F& pos) const
{
	if (!active_ || !collider_ || !collider_->GetIsValid())
	{
		return false;
	}
	return collider_->Contains(pos);
}

void UIBase::DrawCollider(void) const
{
#ifdef _DEBUG
	if (active_ && collider_)
	{
		collider_->Draw();
	}
#endif
}
