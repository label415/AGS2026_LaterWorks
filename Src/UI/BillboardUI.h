#pragma once
#include <DxLib.h>
#include <functional>
#include "../Utility/CommonUtility.h"
#include "../Utility/Utility3D.h"
#include "UIBase.h"

class BillboardUI : public UIBase
{
public:

	// 最大透過度
	static constexpr int MAX_ALPHA = 255;

	// デフォルトUV中心座標
	static constexpr Vector2F DEFAULT_CENTER = { CommonUtility::HALF, CommonUtility::HALF };

	// コンストラクタ
	BillboardUI(
		int img,
		const VECTOR& worldPos = Utility3D::VECTOR_ZERO,
		float size = 1.0f,
		Vector2F center = DEFAULT_CENTER,
		float angle = 0.0f,
		bool disableZBuffer = true,
		int alpha = MAX_ALPHA);

	// デストラクタ
	~BillboardUI(void) override = default;

	// 更新
	void Update(void)override;

	// 描画
	void Draw(void)override;

	// 解放
	void Release(void)override;

	// 3Dワールド座標設定
	void SetWorldPos(const VECTOR& worldPos) { worldPos_ = worldPos; }

	// 3Dワールド座標取得
	const VECTOR& GetWorldPos(void) const { return worldPos_; }

	// ビルボード描画サイズ設定
	void SetBillboardSize(float size) { billboardSize_ = size; size_ = { size, size }; }

	// ビルボード描画サイズ取得
	float GetBillboardSize(void) const { return billboardSize_; }

	// 中心位置（UV基準）設定
	void SetCenter(Vector2F center) { center_ = center; }

	// 中心位置（UV基準）取得
	Vector2F GetCenter(void) const { return center_; }

	// 回転角設定
	void SetAngle(float angle) { angle_ = angle; }

	// 回転角取得
	float GetAngle(void) const { return angle_; }

	// Zバッファ無効化フラグ設定
	void SetDisableZBuffer(bool disable) { disableZBuffer_ = disable; }

	// Zバッファ無効化フラグ取得
	bool GetDisableZBuffer(void) const { return disableZBuffer_; }

	// 透過度設定（0～255）
	void SetAlpha(int alpha);

	// 透過度取得
	int GetAlpha(void) const { return alpha_; }

	// 3Dワールド座標取得関数をバインドする
	void BindWorldPos(std::function<VECTOR(void)> posGetter);

	// 有効・無効判定関数をバインドする
	void BindActive(std::function<bool(void)> activeGetter);

private:

	// 描画する3Dワールド座標
	VECTOR worldPos_;

	// ビルボード中心（UV基準）
	Vector2F center_;

	// ビルボード描画サイズ
	float billboardSize_;

	// 描画回転角
	float angle_;

	// 描画時にZバッファを無効化するか
	bool disableZBuffer_;

	// 描画透過度
	int alpha_;

	// 座標・表示状態取得用コールバック
	std::function<VECTOR(void)> posGetter_;
	std::function<bool(void)> activeGetter_;

};
