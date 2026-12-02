#pragma once
#include <chrono>
#include <DxLib.h>
#include <memory>
#include <vector>
#include "../../Template/Singleton.h"

class SceneBase;
class Fader;
class Camera;
class Loading;

class SceneManager : public Singleton<SceneManager>
{

	friend class Singleton<SceneManager>;

public:

	// シーン名
	enum class SCENE_ID
	{
		NONE,
		TITLE,
		GAME,
		PAUSE,
		DEBUG,
	};

	// 背景色
	static constexpr int BACKGROUND_COLOR_R = 0;
	static constexpr int BACKGROUND_COLOR_G = 0;
	static constexpr int BACKGROUND_COLOR_B = 0;

	// ディレクショナルライトの方向
	static constexpr VECTOR LIGHT_DIRECTION = { -0.5f, -1.0f, -0.5f };
	// ライトのディフューズカラー値
	static constexpr COLOR_F LIGHT_DIFF_COLOR = { 1.0f, 1.0f, 0.95f, 1.0f };
	// ライトのアンビエントカラー値
	static constexpr COLOR_F LIGHT_AMB_COLOR = { 0.4f, 0.4f, 0.45f, 1.0f };

	// フォグカラー値
	static constexpr int FOG_COLOR_R = 5;
	static constexpr int FOG_COLOR_G = 5;
	static constexpr int FOG_COLOR_B = 5;
	// フォグ表示範囲
	static constexpr float FOG_START = 10000.0f;
	static constexpr float FOG_END = 20000.0f;

	// 初期化
	void Init(void);

	// 3Dの初期化
	void Init3D(void);

	// 更新
	void Update(void);

	// 描画
	void Draw(void);

	// リソースの破棄
	void Release(void);

	// 積まれているシーンのデバッグ描画（当たり判定等）を実行する
	void DrawSceneDebug(void) const;

	// シーン遷移(要求のみ受け付け、Updateの最後に実行する)
	void ChangeScene(SCENE_ID sceneId);

	// シーン追加
	void PushScene(SCENE_ID sceneId);

	// シーン解放(要求のみ受け付け、Updateの最後に実行する)
	void PopScene(void);

	// デルタタイムの取得
	float GetDeltaTime(void) const { return FIXED_DELTA_TIME; }

	// カメラの取得
	std::shared_ptr<Camera> GetCamera(void) const { return camera_; }

	// 現在のシーンID
	SCENE_ID GetSceneID(void) const { return sceneId_; }

private:

	// 固定フレームレートと固定デルタタイム
	static constexpr float FIXED_FPS = 60.0f;
	static constexpr float FIXED_DELTA_TIME = 1.0f / FIXED_FPS;

	// 現在のシーンID
	SCENE_ID sceneId_;

	// 次に遷移するシーンID
	SCENE_ID nextSceneId_;

	// 各種シーン
	std::vector<std::unique_ptr<SceneBase>> scenes_;

	// 積まれているシーンに対応するシーンID履歴
	std::vector<SCENE_ID> sceneIds_;

	// カメラ
	std::shared_ptr<Camera> camera_;

	// ロード画面
	std::unique_ptr<Loading> load_;

	// デルタタイム
	std::chrono::system_clock::time_point preTime_;

	// フレーム間の経過時間
	float deltaTime_;

	// デフォルトコンストラクタをprivateにして、外部から生成できない様にする
	SceneManager(void);

	// コピーコンストラクタ
	SceneManager(const SceneManager& instance) = delete;

	// デストラクタ
	~SceneManager(void) override = default;

	// 指定されたシーンIDのインスタンスを生成する
	std::unique_ptr<SceneBase> CreateScene(SCENE_ID sceneId);

	// シーン遷移の実行
	void DoChangeScene(void);

	// 積まれている全シーンの解放
	void ReleaseAllScenes(void);

	// リソース解放
	void ResetSceneResources(void);

};