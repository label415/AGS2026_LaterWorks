#include "pch.h"
#include "../../../../../Manager/Common/SoundManager.h"
#include "../../../../../Utility/Utility3D.h"
#include "../EnemyBoss.h"
#include "BossWaitAndSeeState.h"

BossWaitAndSeeState::BossWaitAndSeeState(const float& moveSpeed, int animNo)
	: moveSpeed_(moveSpeed)
	, animNo_(animNo)
{
}

void BossWaitAndSeeState::StartState(EnemyBoss& boss)
{
	// 移動速度を設定
	boss.moveSpeed_ = moveSpeed_;

	// 様子見アニメーションをループ再生
	boss.animationController_->Play(animNo_, true);

	// 移動音SE再生
	boss.sngMng_.PlaySoundId(SoundManager::SOUND_ID::BOSS_WALK, true);
}

void BossWaitAndSeeState::Update(EnemyBoss& boss)
{
	if (boss.targetPos_ == nullptr)return;

	// 正面は常に追尾対象へ向け続ける
	boss.SetTargetDir();

	// 正面方向に直交する水平横移動ベクトルを算出
	VECTOR sideDir = VCross(Utility3D::AXIS_Y, boss.moveDir_);
	sideDir.y = 0.0f;
	if (Utility3D::EqualsVZero(sideDir))return;
	sideDir = VScale(Utility3D::VNormalize(sideDir), 1.0f);

	// 移動量の更新
	boss.movePow_ = VAdd(boss.movePow_, VScale(sideDir, boss.moveSpeed_));

	// 移動量が移動速度を超えないように制限
	if (VSize(boss.movePow_) > boss.moveSpeed_)
	{
		boss.movePow_ = VScale(VNorm(boss.movePow_), boss.moveSpeed_);
	}
}

void BossWaitAndSeeState::EndState(EnemyBoss& boss)
{
	// 移動音SE停止
	boss.sngMng_.StopSound(SoundManager::SOUND_ID::BOSS_WALK);
}