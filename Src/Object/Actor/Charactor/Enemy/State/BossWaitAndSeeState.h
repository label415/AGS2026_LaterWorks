#pragma once
#include "../../StateBase.h"

class EnemyBoss;

// ターゲットを正面に捉えたまま横移動で様子見を行うステート
class BossWaitAndSeeState : public StateBase<EnemyBoss>
{
public:

	// コンストラクタ
	BossWaitAndSeeState(const float& moveSpeed, int animNo);

	// 開始
	void StartState(EnemyBoss& boss) override;

	// 更新
	void Update(EnemyBoss& boss) override;

	// 終了
	void EndState(EnemyBoss& boss) override;

private:

	// 移動速度参照(EnemyDataの値を直接参照)
	const float& moveSpeed_;

	// アニメーション番号
	int animNo_;

	// 横移動の向き(+1.0f: 右 / -1.0f: 左)
	float sideSign_;
};