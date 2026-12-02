#pragma once
#include <vector>
#include "../../Object/Actor/Charactor/Enemy/EnemyBase.h"

class EnemyBase;
class ColliderBase;

class EnemyManager
{
public:

	// コンストラクタ
	EnemyManager(void);

	// デストラクタ
	~EnemyManager(void) = default;

	// 読み込み
	void Load(void);

	// 読み込み後の初期化
	void LoadEnd(void);

	// 更新
	void Update(void);

	// GUi更新
    void UpdateGui(void);

	// 描画
	void Draw(void);

	// 解放
	void Release(void);

	// エネミー
	const std::vector<std::shared_ptr<EnemyBase>>& GetEnemys() const {return enemys_;}

	// エネミー生成
	void Create(void);

private:

	// エネミー
	std::vector<std::shared_ptr<EnemyBase>> enemys_;

};

