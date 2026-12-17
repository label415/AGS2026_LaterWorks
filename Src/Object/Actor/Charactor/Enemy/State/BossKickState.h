#pragma once
#include "../../StateBase.h"

class EnemyBoss;

class BossKickState : public StateBase<EnemyBoss>
{
public:

	// コンストラクタ
	BossKickState(void) = default;

	// 開始
	void StartState(EnemyBoss& boss) override;

	// 更新
	void Update(EnemyBoss& boss) override;

	// 終了
	void EndState(EnemyBoss& boss) override;

private:

	// 蹴り動作フェーズ
	enum class PHASE
	{
		WINDUP, // 溜め位置までの予備動作
		CHARGE, // 特定フレーム往復ループによる溜め動作
		KICK    // 蹴り実行から終了まで
	};

	PHASE phase_ = PHASE::WINDUP;
	float chargeTimer_ = 0.0f;
	bool isPlayedSe_ = false;
};
