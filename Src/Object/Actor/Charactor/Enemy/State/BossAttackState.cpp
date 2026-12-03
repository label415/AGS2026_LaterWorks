#include "../EnemyBoss.h"
#include "BossAttackState.h"

BossAttackState::BossAttackState(int animNo)
	: animNo_(animNo)
{
}

void BossAttackState::StartState(EnemyBoss& boss)
{
	// アニメーションを再生
	boss.animationController_->Play(animNo_, false);
}

void BossAttackState::Update(EnemyBoss& boss)
{
	// アニメーションが終了したかを判定
	if (boss.animationController_->IsEnd())
	{
		boss.GetBlackboard().isActionFinished = true;
	}
}

void BossAttackState::EndState(EnemyBoss& boss)
{
}
