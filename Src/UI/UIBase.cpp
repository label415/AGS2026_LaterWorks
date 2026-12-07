#include "pch.h"
#include "UIBase.h"

UIBase::UIBase(int img, Vector2F pos, Vector2F size)
	: handle_(img)
	, pos_(pos)
	, size_(size)
	, active_(true)
{
}

void UIBase::Release(void)
{
}
