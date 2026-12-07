#pragma once
#include "../../../Template/Vector2Template.h"
#include "ColliderBase2D.h"

class Transform;

class ColliderBox2D : public ColliderBase2D
{
public:
	// コンストラクタ
	ColliderBox2D(
		TAG tag, const Vector2F& pos,
		float width, float height);

	// デストラクタ
	~ColliderBox2D(void) override = default;

	// 境界座標の取得
	float Left(void)   const { return boxPos_.x; }
	float Right(void)  const { return boxPos_.x + boxWidth_; }
	float Top(void)    const { return boxPos_.y; }
	float Bottom(void) const { return boxPos_.y + boxHeight_; }

	// 座標・サイズ設定
	void SetPos(const Vector2F& pos) { boxPos_ = pos; }
	void SetSize(float width, float height) { boxWidth_ = width; boxHeight_ = height; }

	// 点が含まれているか判定
	bool Contains(float px, float py) const override
	{
		return (px >= boxPos_.x && px <= Right() && py >= boxPos_.y && py <= Bottom());
	}
protected:
	// デバッグ用描画
	void DrawDebug(int color) override;
private:
	//ボックスの上下の座標
	Vector2F boxPos_;
	float boxWidth_;
	float boxHeight_;
};

