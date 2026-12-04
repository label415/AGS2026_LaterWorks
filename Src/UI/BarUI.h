#pragma once
#include "UIBase.h"

class CharactorBase;

class BarUI : public UIBase
{
public:

	// 最大透過度
	static constexpr int MAX_ALPHA = 255;

	// コンストラクタ
	BarUI(
		int barImg,
		int frameImg,
		Vector2F pos,
		Vector2F scale = { 1.0f, 1.0f },
		int damageImg = -1,
		float initRate = 1.0f,
		int alpha = MAX_ALPHA);

	// デストラクタ
	~BarUI(void) override = default;

	// 更新
	void Update(void) override;

	// 描画
	void Draw(void) override;

	// 解放
	void Release(void) override;

	// キャラクターを紐づけてHP割合を参照する
	void BindCharacter(const std::shared_ptr<const CharactorBase>& character);
	void BindCharacter(const CharactorBase* character);

	// 任意の割合取得コールバックを紐づける
	void BindRate(std::function<float(void)> rateGetter);

	// 目標割合を設定(0.0f～1.0f)
	void SetRate(float rate);

	// 目標割合を取得
	float GetRate(void) const { return targetRate_; }

	// 現在表示割合を取得
	float GetDisplayRate(void) const { return displayRate_; }

	// ダメージ追従バーの割合を取得
	float GetDamageRate(void) const { return damageRate_; }

	// 透過度設定(0～255)
	void SetAlpha(int alpha);

	// 透過度取得
	int GetAlpha(void) const { return alpha_; }

private:

	// 表示割合の補間速度
	static constexpr float INTERP_SPEED = 12.0f;

	// ダメージ追従バーの補間速度
	static constexpr float DAMAGE_INTERP_SPEED = 3.5f;

	// ダメージ追従開始までの待機時間(秒)
	static constexpr float DAMAGE_DELAY_TIME = 0.4f;

	// 補間スナップしきい値
	static constexpr float SNAP_EPSILON = 0.001f;

	// 枠画像のハンドルID
	int frameImg_;

	// ダメージ追従バーのハンドルID
	int damageImg_;

	// 描画透過度
	int alpha_;

	// 目標割合(0.0f～1.0f)
	float targetRate_;

	// 画面描画に使う現在表示割合
	float displayRate_;

	// ダメージ追従バーの表示割合
	float damageRate_;

	// ダメージ追従開始までの残り待機時間
	float damageDelayTimer_;

	// 割合取得用コールバック
	std::function<float(void)> rateGetter_;

	// 割合に応じたバー画像のクリップ描画
	void DrawClippedBar(int imgHandle, float rate) const;
};