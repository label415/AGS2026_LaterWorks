#pragma once
#include "../../StateBase.h"

class EnemyBoss;

// 単発アクション共通ステート
class BossActionState : public StateBase<EnemyBoss>
{
public:

	// コンストラクタ
	BossActionState(int animNo, bool stopRotate = false, float coolTime = 0.0f);

	// 開始
	void StartState(EnemyBoss& boss) override;

	// 更新
	void Update(EnemyBoss& boss) override;

	// 終了
	void EndState(EnemyBoss& boss) override;

private:

	// 再生するアニメーション番号
	int animNo_;

	// 開始時に向き変更も停止するか
	bool stopRotate_;

	// アニメーション終了時に設定するクールタイム(秒)
	float coolTime_;

};
