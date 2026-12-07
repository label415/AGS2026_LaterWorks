#pragma once
#include "../../StateBase.h"

class EnemyBoss;

class BossAttackState : public StateBase<EnemyBoss>
{
public:

	// コンストラクタ
	BossAttackState(int animNo, float coolTime = 0.0f);

	// 開始
	void StartState(EnemyBoss& boss)override;

	// 更新
	void Update(EnemyBoss& boss)override;

	// 終了
	void EndState(EnemyBoss& boss)override;

private:

	// アニメーション番号
	int animNo_;

	// 攻撃空振りSEを再生済みか
	bool isPlayedAttackSe_ = false;

	// アニメーション終了時に設定するクールタイム(秒)
	float coolTime_;

};

