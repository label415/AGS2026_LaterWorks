#pragma once
#include <vector>
#include "../../StateBase.h"

class EnemyBoss;

class BossAttackState : public StateBase<EnemyBoss>
{
public:

	// コンストラクタ（単発攻撃）
	BossAttackState(int animNo, float coolTime = 0.0f);

	// コンストラクタ（コンボ攻撃）
	BossAttackState(std::vector<int> animNos, float coolTime = 0.0f);

	// 開始
	void StartState(EnemyBoss& boss)override;

	// 更新
	void Update(EnemyBoss& boss)override;

	// 終了
	void EndState(EnemyBoss& boss)override;

private:

	// 再生するアニメーション番号リスト（単発は1件、コンボは複数件）
	std::vector<int> animNos_;

	// 現在のコンボ段インデックス
	size_t comboIndex_ = 0;

	// 攻撃空振りSEを再生済みか
	bool isPlayedAttackSe_ = false;

	// アニメーション終了時に設定するクールタイム(秒)
	float coolTime_;

	// 現在のコンボ段のアニメーションを再生する
	void PlayCurrentCombo(EnemyBoss& boss);

	// 攻撃状態を終了しクールタイムと完了フラグを設定する
	void FinishAttack(EnemyBoss& boss);

};

