#include <algorithm>
#include "../EnemyBoss.h"
#include "BossAl.h"

namespace
{
	// 行動判定に使用する距離閾値
	// ※開始距離と終了距離に差(ヒステリシス)を設け、境界付近での状態往復(チャタリング)を防ぐ
	constexpr float DIST_ATTACK_RANGE = 250.0f; // 攻撃を開始する距離
	constexpr float DIST_WALK_STOP    = 350.0f; // 接近を終了して待機へ戻る距離
	constexpr float DIST_WALK_START   = 450.0f; // 待機から歩き接近を開始する距離
	constexpr float DIST_RUN_STOP     = 650.0f; // 走りから歩きへ速度を落とす距離
	constexpr float DIST_RUN_START    = 800.0f; // 遠距離のため走り接近へ切り替える距離
}

BossAl::BossAl(void)
{
}

BossAl::~BossAl(void)
{
}

void BossAl::Init(void)
{
	// 再初期化に備えて既存ルールをクリア
	rules_.clear();

	// 状態IDをローカル定数にまとめて可読性を上げる
	constexpr int ST_IDLE   = static_cast<int>(EnemyBoss::STATE::IDLE);
	constexpr int ST_WALK   = static_cast<int>(EnemyBoss::STATE::WALK);
	constexpr int ST_RUN    = static_cast<int>(EnemyBoss::STATE::RUN);
	constexpr int ST_CHASE  = static_cast<int>(EnemyBoss::STATE::CHSDR);
	constexpr int ST_ATTACK = static_cast<int>(EnemyBoss::STATE::ATTACK);
	constexpr int ST_DIE    = static_cast<int>(EnemyBoss::STATE::DIE);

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
	auto canAttack        = And(isInFov, And(isAttackRange, IsCoolTimeReady(ST_ATTACK))); // 正面＆射程内＆CT完了

	// --- 1. 終了・復帰条件(高い優先度で確実に待機へ戻す) ---
	// 旋回中：対象を正面(視野角内)にとらえたら待機へ戻る
	AddTransition(ST_CHASE, ST_IDLE, 70, isInFov);

	// 歩き・走り中：十分近づいたら待機へ戻る
	AddTransition({ ST_WALK, ST_RUN }, ST_IDLE, 65, isWalkStop);

	// 攻撃中：攻撃モーション等の行動が完了したら待機へ戻る
	AddTransition(ST_ATTACK, ST_IDLE, 80, isActionFinished);

	// --- 2. 視野角外への対応(旋回) ---
	// 待機中：対象が視野角の外にいるなら旋回へ遷移して正面に向き直す
	AddTransition(ST_IDLE, ST_CHASE, 60, isOutFov);

	// --- 3. 移動速度(歩き⇔走り)の切り替え ---
	// 歩き中：正面かつ対象がさらに離れたら走りへ切り替え
	AddTransition(ST_WALK, ST_RUN, 40, And(isInFov, isRunStart));
	// 走り中：正面かつある程度近づいたら歩きへ落とす
	AddTransition(ST_RUN, ST_WALK, 40, And(isInFov, isRunStop));

	// --- 4. 待機からの接近開始 ---
	// 待機中：正面かつ遠距離なら走りへ(歩きより高優先度)
	AddTransition(ST_IDLE, ST_RUN, 35, And(isInFov, isRunStart));
	// 待機中：正面かつ中距離なら歩きへ
	AddTransition(ST_IDLE, ST_WALK, 30, And(isInFov, isWalkStart));

	// --- 5. 攻撃・死亡の遷移 ---
	// 待機・歩き・走り中：攻撃可能条件を満たしたら攻撃へ遷移
	AddTransition({ ST_IDLE, ST_WALK, ST_RUN }, ST_ATTACK, 50, canAttack);
	// 全状態から最優先：HPが0以下になったら死亡へ割り込み遷移
	AddTransition(ANY_STATE, ST_DIE, 100, isDead);
	(void)canAttack;
	(void)isDead;
	(void)ST_DIE;
}

int BossAl::DecideNextState(const EnemyBlackboard& bb) const
{
	// rules_は優先度降順に並んでいるため、最初に条件を満たしたルールを採用する
	for (const auto& rule : rules_)
	{
		// 遷移元チェック(ANY_STATE または 現在の状態と一致するルールのみ対象)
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

	// 優先度の降順に並び替える(同優先度の場合は登録順を維持)
	std::stable_sort(rules_.begin(), rules_.end(),
		[](const TransitionRule& a, const TransitionRule& b)
		{
			return a.priority > b.priority;
		});
}

// --- 条件式の合成ヘルパー ---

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

// --- 再利用可能な共通条件パーツ ---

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
	// 残りHP割合がrate以下なら成立(フェーズ移行・強化行動などの判定に使用)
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
	// 現在ステートの経過時間がsec秒以上なら成立(一定時間待機後の行動切替等に使用)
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
