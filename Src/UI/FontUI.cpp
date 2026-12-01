#include <algorithm>
#include <DxLib.h>
#include "../Utility/AsoUtility.h"
#include "FontUI.h"

FontUI::FontUI(
	const std::wstring& text,
	Vector2F pos,
	int fontSize,
	int fontThickness,
	int color,
	ALIGN align,
	ResourceManager::SRC fontSrc,
	int alpha)
	: UIBase(-1, pos, { static_cast<float>(fontSize), static_cast<float>(fontThickness) })
	, text_(text)
	, color_(color)
	, align_(align)
	, alpha_(std::clamp(alpha, 0, MAX_ALPHA))
	, useResourceFont_(true)
	, fontSrc_(fontSrc)
	, fontSize_(fontSize)
	, fontThickness_(fontThickness)
	, textGetter_(nullptr)
{
	img_ = ResourceManager::GetInstance().LoadFont(fontSrc_, fontSize_, fontThickness_);
}

FontUI::FontUI(
	int fontHandle,
	const std::wstring& text,
	Vector2F pos,
	int color,
	ALIGN align,
	int alpha)
	: UIBase(fontHandle, pos, AsoUtility::VECTOR2F_ZERO)
	, text_(text)
	, color_(color)
	, align_(align)
	, alpha_(std::clamp(alpha, 0, MAX_ALPHA))
	, useResourceFont_(false)
	, fontSrc_(ResourceManager::SRC::FONT)
	, fontSize_(0)
	, fontThickness_(0)
	, textGetter_(nullptr)
{
}

void FontUI::Update(void)
{
	// バインドされた文字列取得関数があれば最新文字列へ更新
	if (textGetter_)
	{
		text_ = textGetter_();
	}
}

void FontUI::Draw(void)
{
	// 非表示・空文字列・完全透明時は描画しない
	if (!active_ || text_.empty() || alpha_ <= 0)
	{
		return;
	}

	int fontHandle = ResolveFontHandle();
	if (fontHandle < 0)
	{
		return;
	}

	// 揃え位置に応じたX座標補正
	Vector2F drawPos = pos_;
	if (align_ != ALIGN::LEFT)
	{
		int strW = GetDrawStringWidthToHandle(text_.c_str(), -1, fontHandle);
		if (align_ == ALIGN::CENTER)
		{
			drawPos.x -= static_cast<float>(strW) * AsoUtility::HALF;
		}
		else if (align_ == ALIGN::RIGHT)
		{
			drawPos.x -= static_cast<float>(strW);
		}
	}

	// 透過指定がある場合はアルファブレンドを有効化する
	bool useAlpha = (alpha_ < MAX_ALPHA);
	if (useAlpha)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha_);
	}

	// 文字列描画
	DrawStringFToHandle(
		drawPos.x,
		drawPos.y,
		text_.c_str(),
		color_,
		fontHandle);

	// ブレンド設定を元に戻す
	if (useAlpha)
	{
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}

void FontUI::Release(void)
{
	img_ = -1;
	textGetter_ = nullptr;
	UIBase::Release();
}

void FontUI::BindText(std::function<std::wstring(void)> textGetter)
{
	textGetter_ = std::move(textGetter);
	if (textGetter_)
	{
		text_ = textGetter_();
	}
}

void FontUI::SetAlpha(int alpha)
{
	alpha_ = std::clamp(alpha, 0, MAX_ALPHA);
}

int FontUI::ResolveFontHandle(void)
{
	if (!useResourceFont_)
	{
		return img_;
	}

	// シーン切替でResourceManager::Reset()が呼ばれても再取得できるよう更新する
	img_ = ResourceManager::GetInstance().LoadFont(fontSrc_, fontSize_, fontThickness_);
	return img_;
}
