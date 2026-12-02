#include <algorithm>
#include "../Utility/Utility2D.h"
#include "BillboardUI.h"

BillboardUI::BillboardUI(
	int img,
	const VECTOR& worldPos,
	float size,
	Vector2F center,
	float angle,
	bool disableZBuffer,
	int alpha)
	: UIBase(img, Utility2D::VECTOR2F_ZERO, { size, size })
	, worldPos_(worldPos)
	, center_(center)
	, billboardSize_(size)
	, angle_(angle)
	, disableZBuffer_(disableZBuffer)
	, alpha_(std::clamp(alpha, 0, MAX_ALPHA))
	, posGetter_(nullptr)
	, activeGetter_(nullptr)
{
}

void BillboardUI::Update(void)
{
	// 有効・無効状態の同期
	if (activeGetter_)
	{
		active_ = activeGetter_();
	}

	// 表示有効時のみ3D座標を同期
	if (active_ && posGetter_)
	{
		worldPos_ = posGetter_();
	}
}

void BillboardUI::Draw(void)
{
	// 非表示・画像未読み込み・完全透明時は描画しない
	if (!active_ || handle_ < 0 || alpha_ <= 0)
	{
		return;
	}

	// 透過指定がある場合はアルファブレンドを有効化する
	bool useAlpha = (alpha_ < MAX_ALPHA);
	if (useAlpha)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha_);
	}

	// 必要に応じてZバッファを無効化して手前に表示
	if (disableZBuffer_)
	{
		SetUseZBuffer3D(false);
	}

	DrawBillboard3D(
		worldPos_,
		center_.x,
		center_.y,
		billboardSize_,
		angle_,
		handle_,
		true);

	if (disableZBuffer_)
	{
		SetUseZBuffer3D(true);
	}

	// ブレンド設定を元に戻す
	if (useAlpha)
	{
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}

void BillboardUI::Release(void)
{
	posGetter_ = nullptr;
	activeGetter_ = nullptr;
	UIBase::Release();
}

void BillboardUI::SetAlpha(int alpha)
{
	alpha_ = std::clamp(alpha, 0, MAX_ALPHA);
}

void BillboardUI::BindWorldPos(std::function<VECTOR(void)> posGetter)
{
	posGetter_ = std::move(posGetter);
	if (active_ && posGetter_)
	{
		worldPos_ = posGetter_();
	}
}

void BillboardUI::BindActive(std::function<bool(void)> activeGetter)
{
	activeGetter_ = std::move(activeGetter);
	if (activeGetter_)
	{
		active_ = activeGetter_();
	}
}
