#include "pch.h"
#include "../Manager/Common/SceneManager.h"
#include "../Object/Actor/Charactor/CharactorBase.h"
#include "../Utility/CommonUtility.h"
#include "BarUI.h"

BarUI::BarUI(
	int barImg, int frameImg,
	Vector2F pos, Vector2F scale,
	int damageImg, float initRate, int alpha)
	: UIBase(barImg, pos, scale)
	, frameImg_(frameImg)
	, damageImg_(damageImg)
	, alpha_(std::clamp(alpha, 0, MAX_ALPHA))
	, targetRate_(std::clamp(initRate, 0.0f, 1.0f))
	, displayRate_(std::clamp(initRate, 0.0f, 1.0f))
	, damageRate_(std::clamp(initRate, 0.0f, 1.0f))
	, damageDelayTimer_(0.0f)
	, rateGetter_(nullptr)
{
}

void BarUI::Update(void)
{
	// バインド先から最新の割合を取得して目標割合を更新
	if (rateGetter_)
	{
		SetRate(rateGetter_());
	}

	const float dt = SceneManager::GetInstance().GetDeltaTime();

	// 本体バーの表示割合を目標割合へ滑らかに補間
	const float diff = targetRate_ - displayRate_;
	if (std::fabsf(diff) <= SNAP_EPSILON)
	{
		displayRate_ = targetRate_;
	}
	else
	{
		const float t = (std::min)(1.0f, INTERP_SPEED * dt);
		displayRate_ = CommonUtility::Lerp(displayRate_, targetRate_, t);
	}

	// ダメージ追従バーの更新
	if (damageRate_ <= targetRate_)
	{
		damageRate_ = targetRate_;
		damageDelayTimer_ = 0.0f;
	}
	else if (damageDelayTimer_ > 0.0f)
	{
		damageDelayTimer_ -= dt;
	}
	else
	{
		const float dmgDiff = damageRate_ - targetRate_;
		if (dmgDiff <= SNAP_EPSILON)
		{
			damageRate_ = targetRate_;
		}
		else
		{
			const float t = (std::min)(1.0f, DAMAGE_INTERP_SPEED * dt);
			damageRate_ = CommonUtility::Lerp(damageRate_, targetRate_, t);
		}
	}
}

void BarUI::Draw(void)
{
	// 非表示・完全透明時は描画しない
	if (!active_ || alpha_ <= 0) return;

	const bool useAlpha = (alpha_ < MAX_ALPHA);
	if (useAlpha)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha_);
	}

	// 背景枠の描画
	if (frameImg_ >= 0)
	{
		Vector2F frameSize;
		GetGraphSizeF(frameImg_, &frameSize.x, &frameSize.y);
		DrawRotaGraph3F(
			pos_.x, pos_.y,
			frameSize.x * CommonUtility::HALF,
			frameSize.y * CommonUtility::HALF,
			size_.x, size_.y,
			0.0f, frameImg_, true);
	}

	// ダメージ追従バーの描画
	DrawClippedBar(damageImg_, damageRate_);

	// メインバーの描画
	DrawClippedBar(handle_, displayRate_);

	if (useAlpha)
	{
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}

void BarUI::Release(void)
{
	rateGetter_ = nullptr;
	UIBase::Release();
}

void BarUI::BindCharacter(const std::shared_ptr<const CharactorBase>& character)
{
	if (!character)
	{
		BindRate(nullptr);
		return;
	}

	std::weak_ptr<const CharactorBase> weakChar = character;
	BindRate([weakChar](void) -> float
	{
		auto locked = weakChar.lock();
		return locked ? locked->GetHpRate() : 0.0f;
	});
}

void BarUI::BindCharacter(const CharactorBase* character)
{
	if (character == nullptr)
	{
		BindRate(nullptr);
		return;
	}

	BindRate([character](void) -> float
	{
		return character->GetHpRate();
	});
}

void BarUI::BindRate(std::function<float(void)> rateGetter)
{
	rateGetter_ = std::move(rateGetter);
	if (rateGetter_)
	{
		SetRate(rateGetter_());
		displayRate_ = targetRate_;
		damageRate_ = targetRate_;
		damageDelayTimer_ = 0.0f;
	}
}

void BarUI::SetRate(float rate)
{
	const float nextRate = std::clamp(rate, 0.0f, 1.0f);
	// 新たに減少した場合はダメージ追従待機タイマーをセット
	if (nextRate < targetRate_ && damageRate_ > nextRate && damageDelayTimer_ <= 0.0f)
	{
		damageDelayTimer_ = DAMAGE_DELAY_TIME;
	}
	targetRate_ = nextRate;
}

void BarUI::SetAlpha(int alpha)
{
	alpha_ = std::clamp(alpha, 0, MAX_ALPHA);
}

void BarUI::DrawClippedBar(int imgHandle, float rate) const
{
	if (imgHandle < 0 || rate <= 0.0f) return;

	Vector2 srcSize;
	GetGraphSize(imgHandle, &srcSize.x, &srcSize.y);
	if (srcSize.x <= 0 || srcSize.y <= 0) return;

	const float clampedRate = std::clamp(rate, 0.0f, 1.0f);
	const float drawW = static_cast<float>(srcSize.x) * size_.x;
	const float drawH = static_cast<float>(srcSize.y) * size_.y;
	const float left = pos_.x - drawW * CommonUtility::HALF;
	const float top = pos_.y - drawH * CommonUtility::HALF;
	const float bottom = top + drawH;

	const int srcWidth = static_cast<int>(static_cast<float>(srcSize.x) * clampedRate);
	const float currentRight = left + static_cast<float>(srcWidth) * size_.x;
	if (srcWidth <= 0) return;

	DrawRectExtendGraphF(
		left, top,
		currentRight, bottom,
		0, 0,
		srcWidth, srcSize.y,
		imgHandle, true);
}