#pragma once
#include "../../StateBase.h"

class EnemyBoss;

// 単発アクション（ひるみ・ガード・被ダメージ・死亡等）共通ステート
class BossActionState : public StateBase<EnemyBoss>
{
public:

	// コンストラクタ
	BossActionState(int animNo, bool stopRotate = false);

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
};
