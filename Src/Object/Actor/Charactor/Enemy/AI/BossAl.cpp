#include "pch.h"
#include "../EnemyBoss.h"
#include "BossAl.h"

namespace
{
	// 行動判定に使用する距離閾値
	constexpr float DIST_ATTACK_RANGE = EnemyBoss::DIST_ATTACK_RANGE; // 攻撃を開始する距離
	constexpr float DIST_WALK_STOP    = 350.0f; // 接近を終了して待機へ戻る距離
	constexpr float DIST_WALK_START   = 450.0f; // 待機から歩き接近を開始する距離
	constexpr float DIST_RUN_STOP     = 650.0f; // 走りから歩きへ速度を落とす距離
	constexpr float DIST_RUN_START    = 800.0f; // 遠距離のため走り接近へ切り替える距離
	constexpr float TIME_WAIT_AND_SEE = 2.5f;   // 横移動の様子見を行う時間
}

BossAl::BossAl(void){}

void BossAl::Init(void)
{
	// 再初期化に備えて既存ルールをクリア
	rules_.clear();

	// 状態IDをローカル定数にまとめて可読性を上げる
	constexpr int ST_IDLE            = static_cast<int>(EnemyBoss::STATE::IDLE);
	constexpr int ST_WALK            = static_cast<int>(EnemyBoss::STATE::WALK);
	constexpr int ST_RUN             = static_cast<int>(EnemyBoss::STATE::RUN);
	constexpr int ST_CHASE           = static_cast<int>(EnemyBoss::STATE::CHSDR);
	constexpr int ST_WAIT_AND_SEE    = static_cast<int>(EnemyBoss::STATE::WAIT_AND_SEE);
	constexpr int ST_ONE_HAND_ATTACK = static_cast<int>(EnemyBoss::STATE::ONE_HAND_ATTACK);
	constexpr int ST_ONE_HAND_COMBO  = static_cast<int>(EnemyBoss::STATE::ONE_HAND_CONMO);
	constexpr int ST_TWO_HAND_ATTACK = static_cast<int>(EnemyBoss::STATE::TWO_HAND_ATTACK);
	constexpr int ST_TWO_HAND_COMBO  = static_cast<int>(EnemyBoss::STATE::TWO_HAND_CONMO);
	constexpr int ST_KICK            = static_cast<int>(EnemyBoss::STATE::KICK);
	constexpr int ST_FLINCHING       = static_cast<int>(EnemyBoss::STATE::FLINCHING);
	constexpr int ST_GUARD           = static_cast<int>(EnemyBoss::STATE::GUARD);
	constexpr int ST_DAMAGE          = static_cast<int>(EnemyBoss::STATE::DAMAGE);
	constexpr int ST_DIE             = static_cast<int>(EnemyBoss::STATE::DIE);

	// --- 再利用する共通条件式を作成 ---
	auto isDead           = IsDead();                                                 // HPが0以下
	auto isActionFinished = IsActionFinished();                                       // 現在の行動が完了
	auto isInFov          = IsInFov(EnemyBoss::FOV_HALF_ANGLE);                       // 正面視野角内
	auto isOutFov         = Not(isInFov);                                             // 正面視野角外
	auto isAttackRange    = IsDistLessEq(DIST_ATTACK_RANGE);                          // 攻撃射程内
	auto isWalkStop       = IsDistLessEq(DIST_WALK_STOP);                             // 接近完了距離内
	auto isWalkStart      = IsDistGreater(DIST_WALK_START);                           // 歩き開始距離外
	auto isRunStop        = IsDistLessEq(DIST_RUN_STOP);                              // 走り解除距離内
	auto isRunStart       = IsDistGreater(DIST_RUN_START);                            // 走り開始距離外
	auto canAttack        = And(isInFov, And(isAttackRange, IsCoolTimeReady(ST_ONE_HAND_ATTACK))); // 正面＆射程内＆CT完了
	auto comboAttack		  = And(isInFov, And(isAttackRange, IsCoolTimeReady(ST_ONE_HAND_COMBO))); // 正面＆射程内＆CT完了
	auto kickAttack       = And(isInFov, And(isAttackRange, IsCoolTimeReady(ST_KICK))); // 正面＆射程内＆CT完了

	// HPが0以下になったら死亡へ割り込み遷移
	AddTransition(ANY_STATE, ST_DIE, 100, isDead);

	// 待機・歩き・走り・様子見中：攻撃可能条件を満たしたら攻撃へ遷移
	AddTransition({ ST_IDLE, ST_WALK, ST_RUN, ST_WAIT_AND_SEE, ST_CHASE }, ST_KICK, 100, kickAttack);
	AddTransition({ ST_IDLE, ST_WALK, ST_RUN, ST_WAIT_AND_SEE, ST_CHASE }, ST_ONE_HAND_COMBO, 80, comboAttack);

	// 攻撃・リアクション中：行動が完了したら待機へ戻る
	AddTransition({ ST_ONE_HAND_ATTACK, ST_ONE_HAND_COMBO, ST_TWO_HAND_ATTACK
		, ST_TWO_HAND_COMBO, ST_KICK, ST_FLINCHING, ST_GUARD, ST_DAMAGE }, ST_IDLE, 80, isActionFinished);

	/// 待機中
	// 正面かつ遠距離なら走りへ
	AddTransition(ST_IDLE, ST_RUN, 35, And(isInFov, isRunStart));
	// 正面かつ中距離なら歩きへ
	AddTransition(ST_IDLE, ST_WALK, 30, And(isInFov, isWalkStart));
	// 正面かつ様子見距離内なら横移動の様子見へ
	AddTransition(ST_IDLE, ST_WAIT_AND_SEE, 25, And(isInFov, IsDistInRange(DIST_ATTACK_RANGE, DIST_WALK_START)));
	// 対象が視野角の外にいるなら旋回へ遷移して正面に向き直す
	AddTransition(ST_IDLE, ST_CHASE, 60, isOutFov);

	/// 旋回中
	// 対象を正面にとらえたら待機へ戻る
	AddTransition(ST_CHASE, ST_IDLE, 70, isInFov);

	/// 歩き中
	// 正面かつ対象がさらに離れたら走りへ切り替え
	AddTransition(ST_WALK, ST_RUN, 40, And(isInFov, isRunStart));
	// 十分近づいたら横移動へ切り替え
	AddTransition(ST_WALK, ST_WAIT_AND_SEE, 45, And(isInFov, isWalkStop));

	/// 走り中
	// 走っているときに、攻撃に切り替える
	AddTransition(ST_RUN, ST_KICK, 65, kickAttack);

	/// 横移動中
	// 遠距離に離れたら走りへ
	AddTransition(ST_WAIT_AND_SEE, ST_RUN, 40, And(isInFov, isRunStart));
	// 距離が開いたら歩き接近へ
	AddTransition(ST_WAIT_AND_SEE, ST_WALK, 35, And(isInFov, isWalkStart));
	// 一定時間経過かつCT完了で片手コンボへ遷移
	AddTransition(ST_WAIT_AND_SEE, ST_ONE_HAND_COMBO, 20,
		And(IsStateElapsedGreaterEq(TIME_WAIT_AND_SEE), IsCoolTimeReady(ST_ONE_HAND_COMBO)));
}

int BossAl::DecideNextState(const EnemyBlackboard& bb) const
{
	// rules_は優先度降順に並んでいるため、最初に条件を満たしたルールを採用する
	for (const auto& rule : rules_)
	{
		// 遷移元チェック
		if (rule.fromState != ANY_STATE && rule.fromState != bb.currentState)
		{
			continue;
		}
		// すでに遷移先と同じ状態であれば無駄な再遷移を防ぐためスキップ
		if (rule.toState == bb.currentState)
		{
			continue;
		}
		// 条件式を評価し、成立した時点で遷移先ステートIDを返す
		if (rule.condition && rule.condition(bb))
		{
			return rule.toState;
		}
	}

	// 該当する遷移ルールが無ければ遷移なしを返す
	return INVALID_STATE;
}

void BossAl::AddTransition(int fromState, int toState, int priority, const Condition& condition)
{
	rules_.push_back({ fromState, toState, priority, condition });

	// 優先度の降順に並び替える(同優先度の場合は登録順を維持するためstable_sortを使用)
	std::stable_sort(rules_.begin(), rules_.end(),
		[](const TransitionRule& a, const TransitionRule& b)
		{
			return a.priority > b.priority;
		});
}

void BossAl::AddTransition(
	std::initializer_list<int> fromStates,
	int toState,
	int priority,
	const Condition& condition)
{
	// 指定された複数の遷移元ステートすべてに同じ遷移ルールを登録
	for (int from : fromStates)
	{
		rules_.push_back({ from, toState, priority, condition });
	}

	// 優先度の降順に並び替える
	std::stable_sort(rules_.begin(), rules_.end(),
		[](const TransitionRule& a, const TransitionRule& b)
		{
			return a.priority > b.priority;
		});
}

BossAl::Condition BossAl::And(const Condition& a, const Condition& b)
{
	// 両方の条件が成立したときのみtrueを返す新しい条件式を生成
	return [a, b](const EnemyBlackboard& bb) { return a(bb) && b(bb); };
}

BossAl::Condition BossAl::Or(const Condition& a, const Condition& b)
{
	// いずれかの条件が成立したときにtrueを返す新しい条件式を生成
	return [a, b](const EnemyBlackboard& bb) { return a(bb) || b(bb); };
}

BossAl::Condition BossAl::Not(const Condition& a)
{
	// 条件の結果を反転して返す新しい条件式を生成
	return [a](const EnemyBlackboard& bb) { return !a(bb); };
}

BossAl::Condition BossAl::IsInFov(float halfAngleDeg)
{
	// 正面からの角度がhalfAngleDeg度以下なら視野角内
	return [halfAngleDeg](const EnemyBlackboard& bb)
	{
		return bb.angleToPlayer <= halfAngleDeg;
	};
}

BossAl::Condition BossAl::IsOutOfFov(float halfAngleDeg)
{
	// 正面からの角度がhalfAngleDeg度より大きければ視野角外
	return [halfAngleDeg](const EnemyBlackboard& bb)
	{
		return bb.angleToPlayer > halfAngleDeg;
	};
}

BossAl::Condition BossAl::IsDistLessEq(float dist)
{
	// 対象との距離がdist以下なら成立
	return [dist](const EnemyBlackboard& bb)
	{
		return bb.distance <= dist;
	};
}

BossAl::Condition BossAl::IsDistGreater(float dist)
{
	// 対象との距離がdistより大きければ成立
	return [dist](const EnemyBlackboard& bb)
	{
		return bb.distance > dist;
	};
}

BossAl::Condition BossAl::IsDistInRange(float minDist, float maxDist)
{
	// 対象との距離がminDist以上かつmaxDist以下なら成立
	return [minDist, maxDist](const EnemyBlackboard& bb)
	{
		return bb.distance >= minDist && bb.distance <= maxDist;
	};
}

BossAl::Condition BossAl::IsHpRateLessEq(float rate)
{
	// 残りHP割合がrate以下なら成立
	return [rate](const EnemyBlackboard& bb)
	{
		return bb.hpRate <= rate;
	};
}

BossAl::Condition BossAl::IsDead(void)
{
	// 残りHP割合が0以下なら死亡とみなす
	return [](const EnemyBlackboard& bb)
	{
		return bb.hpRate <= 0.0f;
	};
}

BossAl::Condition BossAl::IsActionFinished(void)
{
	// 現在のステート側で行動完了フラグが立てられていれば成立
	return [](const EnemyBlackboard& bb)
	{
		return bb.isActionFinished;
	};
}

BossAl::Condition BossAl::IsStateElapsedGreaterEq(float sec)
{
	// 現在ステートの経過時間がsec秒以上なら成立
	return [sec](const EnemyBlackboard& bb)
	{
		return bb.stateElapsedTime >= sec;
	};
}

BossAl::Condition BossAl::IsCoolTimeReady(int key)
{
	// 指定キーの残りクールタイムが0以下なら再使用可能
	return [key](const EnemyBlackboard& bb)
	{
		return bb.GetCoolTime(key) <= 0.0f;
	};
}
