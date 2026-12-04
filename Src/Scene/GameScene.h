#pragma once
#include "../Common/ShadowMap.h"
#include "../Manager/Game/CollisionManager.h"
#include "../Manager/Game/UiManager.h"
#include "../Object/Actor/Stage/SkyDome.h"
#include "../Object/Actor/Stage/Stage.h"
#include "SceneBase.h"

class Player;
class Camera;
class EnemyManager;
class EnemyBase;
class ColliderCapsule;
class ActorBase;
class CharactorBase;

class GameScene : public SceneBase
{
public:

	// コンストラクタ
	GameScene(void);

	// デストラクタ
	~GameScene(void) override = default;

	// 読み込み
	void Load(void)override;

	// 読み込み後の初期化
	void LoadEnd(void)override;

	// 更新
	void Update(void) override;

	// 描画
	void Draw(void) override;

	// デバッグ描画
	void DrawDebug(void) override;

	// オブジェクト描画
	void ObjectDraw(void);

	// 解放
	void Release(void) override;

private:

	// シャドウマップ解像度
	static constexpr int SHADOW_MAP_RESOLUTION = 2048;
	// シャドウマップ範囲
	static constexpr float SHADOW_MAP_DIFF = 1000.0f;
	// シャドウマップ最大描画倍率
	static constexpr float SHADOW_MAP_MAX_DRAW = 1.5f;
	// シャドウマップ最低描画倍率
	static constexpr float SHADOW_MAP_MIN_DRAW = -1.0f;

	// リザルト画像の大きさ
	static constexpr float RESULT_UI_SIZE = 1.0f;
	// リザルトブレンドパラメータ倍率
	static constexpr float RESULT_UI_ALPHA_MAGNIFICATION = 255.0f;

	// リザルト状態
	enum class RESULT_STATE
	{
		NONE,
		GAME_OVER,
		GAME_CLEAR,
	};

	// スカイドーム
	std::unique_ptr<SkyDome> skydome_;

	// ステージ
	std::unique_ptr<Stage> stage_;

	// プレイヤー
	std::shared_ptr<Player> player_;

	// エネミー
	std::shared_ptr<EnemyManager> enemys_;

	// カメラ
	std::shared_ptr<Camera> camera_;

	// シャドウマップ
	std::unique_ptr<ShadowMap> shadowMap_;

	// 衝突管理
	std::unique_ptr<CollisionManager> collisionManager_;

	// UI管理
	std::unique_ptr<UIManager> uiManager_;

	// リザルト状態と表示経過時間
	RESULT_STATE resultState_;
	float resultTimer_;

	// UI一括登録
	void RegisterGameUIs(void);

	// 追尾対象更新
	void UpdateAutoLockOn(void);

	// リザルト表示開始
	void StartResult(RESULT_STATE state);

	// シーン変更（遷移を実行した場合true）
	bool UpdateResult(void);

	// コライダー登録
	void RegisterActorColliders(const ActorBase& actor);
	void RegisterCharacterColliders(const CharactorBase& character);

};
