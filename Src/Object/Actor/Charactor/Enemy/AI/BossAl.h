#pragma once
#include <functional>
#include <initializer_list>
#include <vector>
#include "EnemyBlackboard.h"

// ボスエネミーの意思決定
class BossAl
{
public:

	// 遷移なしを表す状態ID
	static constexpr int INVALID_STATE = -1;

	// どの状態からでも評価対象にする遷移元ID(割り込み遷移用)
	static constexpr int ANY_STATE = -1;

	// ブラックボードを受け取り真偽を返す再利用可能な条件式の型
	using Condition = std::function<bool(const EnemyBlackboard&)>;

	// コンストラクタ
	BossAl(void);

	// デストラクタ
	~BossAl(void) = default;

	// ボスの全遷移条件ルールを登録・初期化する
	void Init(void);

	// ブラックボードを優先度順に評価し、次に遷移すべき状態IDを返す
	int DecideNextState(const EnemyBlackboard& bb) const;


	// 2つの条件式をAND合成する
	static Condition And(const Condition& a, const Condition& b);

	// 2つの条件式をOR合成する
	static Condition Or(const Condition& a, const Condition& b);

	// 条件式の真偽を反転する
	static Condition Not(const Condition& a);


	// 対象がボスの正面視野角以内にいるか
	static Condition IsInFov(float halfAngleDeg);

	// 対象がボスの正面視野角より外にいるか
	static Condition IsOutOfFov(float halfAngleDeg);

	// 対象との距離が指定値以下か
	static Condition IsDistLessEq(float dist);

	// 対象との距離が指定値より大きいか
	static Condition IsDistGreater(float dist);

	// 対象との距離が指定範囲内か
	static Condition IsDistInRange(float minDist, float maxDist);

	// 残りHP割合(0.0～1.0)が指定値(rate)以下か
	static Condition IsHpRateLessEq(float rate);

	// HPが0以下(死亡状態)になったか
	static Condition IsDead(void);

	// 現在の行動(攻撃・モーション等)が完了したか
	static Condition IsActionFinished(void);

	// 現在の状態になってから指定秒数(sec)以上経過したか
	static Condition IsStateElapsedGreaterEq(float sec);

	// 指定キー(状態IDやスキルID)のクールタイムが終了しているか
	static Condition IsCoolTimeReady(int key);

private:

	// 1件分の状態遷移ルール
	struct TransitionRule
	{
		// 遷移元の状態ID
		int fromState = ANY_STATE;
		// 遷移先の状態ID
		int toState = INVALID_STATE;
		// 優先度
		int priority = 0;
		// 遷移を発火させる条件式
		Condition condition;
	};

	// 登録済みの遷移ルール一覧(常に優先度の降順でソートされる)
	std::vector<TransitionRule> rules_;

	// 単一の遷移元ステートに対して遷移ルールを追加する
	void AddTransition(int fromState, int toState, int priority, const Condition& condition);

	// 複数の遷移元ステートに対して同じ遷移ルールを一括追加する
	void AddTransition(
		std::initializer_list<int> fromStates,
		int toState,
		int priority,
		const Condition& condition);
};
