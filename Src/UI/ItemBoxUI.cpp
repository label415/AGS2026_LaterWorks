#include "pch.h"
#include "../Utility/CommonUtility.h"
#include "ItemBoxUI.h"

ItemBoxUI::ItemBoxUI(
	int boxImg,
	int itemImg,
	int fontHandle,
	Vector2F pos,
	Vector2F boxScale,
	Vector2F itemScale,
	Vector2F textOffset,
	int initCount,
	int textColor,
	int alpha)
	: UIBase(boxImg, pos, boxScale)
	, itemImg_(itemImg)
	, fontHandle_(fontHandle)
	, itemScale_(itemScale)
	, textOffset_(textOffset)
	, count_((std::max)(0, initCount))
	, textColor_(textColor)
	, alpha_(std::clamp(alpha, 0, MAX_ALPHA))
	, countGetter_(nullptr)
{
}

void ItemBoxUI::Update(void)
{
	if (countGetter_)
	{
		SetCount(countGetter_());
	}
}

void ItemBoxUI::Draw(void)
{
	// 非表示・完全透明時は描画しない
	if (!active_ || alpha_ <= 0) return;

	const bool useAlpha = (alpha_ < MAX_ALPHA);
	if (useAlpha)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha_);
	}

	// アイテムボックス枠の描画
	DrawCenteredGraph(handle_, size_);

	// アイテムアイコン（回復瓶等）の描画
	DrawCenteredGraph(itemImg_, itemScale_);

	// 所持個数のフォント描画（ボックス右下・右揃え）
	if (fontHandle_ >= 0)
	{
		const std::wstring countText = std::to_wstring(count_);
		const int strW = GetDrawStringWidthToHandle(countText.c_str(), -1, fontHandle_);
		const float drawX = pos_.x + textOffset_.x - static_cast<float>(strW);
		const float drawY = pos_.y + textOffset_.y;

		DrawStringFToHandle(
			drawX + SHADOW_OFFSET,
			drawY + SHADOW_OFFSET,
			countText.c_str(),
			SHADOW_COLOR,
			fontHandle_);

		DrawStringFToHandle(
			drawX,
			drawY,
			countText.c_str(),
			textColor_,
			fontHandle_);
	}

	if (useAlpha)
	{
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}

void ItemBoxUI::Release(void)
{
	fontHandle_ = -1;
	countGetter_ = nullptr;
	UIBase::Release();
}

void ItemBoxUI::BindCount(std::function<int(void)> countGetter)
{
	countGetter_ = std::move(countGetter);
	if (countGetter_)
	{
		SetCount(countGetter_());
	}
}

void ItemBoxUI::SetAlpha(int alpha)
{
	alpha_ = std::clamp(alpha, 0, MAX_ALPHA);
}

void ItemBoxUI::DrawCenteredGraph(int imgHandle, const Vector2F& scale) const
{
	if (imgHandle < 0) return;

	Vector2F imgSize;
	GetGraphSizeF(imgHandle, &imgSize.x, &imgSize.y);
	if (imgSize.x <= 0.0f || imgSize.y <= 0.0f) return;

	DrawRotaGraph3F(
		pos_.x, pos_.y,
		imgSize.x * CommonUtility::HALF,
		imgSize.y * CommonUtility::HALF,
		scale.x, scale.y,
		0.0f, imgHandle, true);
}