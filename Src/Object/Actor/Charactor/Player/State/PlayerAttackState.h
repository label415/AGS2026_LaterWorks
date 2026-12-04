#pragma once
#include "../../StateBase.h"

class Player;

class PlayerAttackState : public StateBase<Player>
{
public:

	// コンストラクタ
	PlayerAttackState(void);

	// 開始
	void StartState(Player& player)override;

	// 更新
	void Update(Player& player)override;

	// 終了
	void EndState(Player& player)override;

private:

	// 現在のコンボ段で攻撃空振りSEを再生済みか
	bool isPlayedAttackSe_ = false;

};

