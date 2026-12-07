#include "pch.h"
#include "../Manager/Common/InputManager.h"
#include "../Object/Common/Collider2D/ColliderBox2D.h"
#include "../Utility/CommonUtility.h"
#include "ButtonUI.h"

ButtonUI::ButtonUI(
	Vector2F pos,
	Vector2F size,
	int img,
	std::unique_ptr<ColliderBase2D> collider,
	int alpha)
	: UIBase(img, pos, size)
	, collider_(std::move(collider))
	, label_(nullptr)
	, onClick_(nullptr)
	, alpha_(std::clamp(alpha, 0, MAX_ALPHA))
	, isHovered_(false)
	, isSelected_(false)
{
	if (!collider_ && size_.x > 0.0f && size_.y > 0.0f)
	{
		const Vector2F topLeft = {
			pos_.x - size_.x * CommonUtility::HALF,
			pos_.y - size_.y * CommonUtility::HALF
		};
		collider_ = std::make_unique<ColliderBox2D>(
			ColliderBase2D::TAG::UI,
			topLeft,
			size_.x,
			size_.y);
	}
	else if (collider_)
	{
		pos_ = GetCenterPos();
	}
}

void ButtonUI::Update(void)
{
	if (!active_)
	{
		isHovered_ = false;
		return;
	}

	const Vector2 mPos = InputManager::GetInstance().GetMousePos();
	isHovered_ = Contains(static_cast<float>(mPos.x), static_cast<float>(mPos.y));

	if (label_)
	{
		label_->Update();
	}
}

void ButtonUI::Draw(void)
{
	// 非表示・完全透明時は描画しない
	if (!active_ || alpha_ <= 0) return;

	if (handle_ >= 0)
	{
		Vector2F imgSize;
		GetGraphSizeF(handle_, &imgSize.x, &imgSize.y);
		if (imgSize.x > 0.0f && imgSize.y > 0.0f)
		{
			const bool useAlpha = (alpha_ < MAX_ALPHA);
			if (useAlpha)
			{
				SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha_);
			}

			DrawRotaGraph3F(
				pos_.x, pos_.y,
				imgSize.x * CommonUtility::HALF,
				imgSize.y * CommonUtility::HALF,
				size_.x, size_.y,
				0.0f, handle_, true);

			if (useAlpha)
			{
				SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			}
		}
	}

	if (label_)
	{
		label_->Draw();
	}
}

void ButtonUI::Release(void)
{
	collider_.reset();
	if (label_)
	{
		label_->Release();
		label_.reset();
	}
	onClick_ = nullptr;
	isHovered_ = false;
	isSelected_ = false;
	UIBase::Release();
}

void ButtonUI::SetPos(Vector2F pos)
{
	UIBase::SetPos(pos);
	SyncLayout();
}

void ButtonUI::SetSize(Vector2F size)
{
	UIBase::SetSize(size);
	SyncLayout();
}

void ButtonUI::SetCollider(std::unique_ptr<ColliderBase2D> collider)
{
	collider_ = std::move(collider);
	if (collider_)
	{
		pos_ = GetCenterPos();
	}
	if (label_)
	{
		label_->SetPos(GetCenterPos());
	}
}

bool ButtonUI::Contains(const Vector2F& pos) const
{
	if (!active_ || !collider_ || !collider_->GetIsValid())
	{
		return false;
	}
	return collider_->Contains(pos);
}

bool ButtonUI::Contains(float px, float py) const
{
	return Contains(Vector2F{ px, py });
}

Vector2F ButtonUI::GetCenterPos(void) const
{
	if (const auto* box = dynamic_cast<const ColliderBox2D*>(collider_.get()))
	{
		return {
			(box->Left() + box->Right()) * CommonUtility::HALF,
			(box->Top() + box->Bottom()) * CommonUtility::HALF
		};
	}
	return pos_;
}

void ButtonUI::DrawCollider(void) const
{
#ifdef _DEBUG
	if (active_ && collider_)
	{
		collider_->Draw();
	}
#endif
}

void ButtonUI::SetLabel(
	int fontHandle,
	const std::wstring& text,
	int color,
	FontUI::ALIGN align,
	int alpha)
{
	label_ = std::make_unique<FontUI>(
		fontHandle,
		text,
		GetCenterPos(),
		color,
		align,
		alpha,
		true);
}

void ButtonUI::SetOnClick(std::function<void(void)> onClick)
{
	onClick_ = std::move(onClick);
}

void ButtonUI::InvokeClick(void)
{
	if (!active_ || !onClick_) return;
	onClick_();
}

void ButtonUI::SetAlpha(int alpha)
{
	alpha_ = std::clamp(alpha, 0, MAX_ALPHA);
	if (label_)
	{
		label_->SetAlpha(alpha_);
	}
}

void ButtonUI::SyncLayout(void)
{
	if (auto* box = dynamic_cast<ColliderBox2D*>(collider_.get()))
	{
		const Vector2F topLeft = {
			pos_.x - size_.x * CommonUtility::HALF,
			pos_.y - size_.y * CommonUtility::HALF
		};
		box->SetPos(topLeft);
		box->SetSize(size_.x, size_.y);
	}
	if (label_)
	{
		label_->SetPos(GetCenterPos());
	}
}
