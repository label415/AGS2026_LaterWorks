#pragma once  
#include "../Manager/Game/UiManager.h"
#include "SceneBase.h"

class SkyDome;

class TitleScene : public SceneBase
{
public:

	// 選択リスト
	enum class LIST
	{
		始める,
		ゲーム終了,
		MAX
	};

	// コンストラクタ  
	TitleScene(void);

	// デストラクタ  
	~TitleScene(void) override = default;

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

	// 解放  
	void Release(void) override;

private:
	// タイトル画像サイズ
	static constexpr float TITLE_IMG_SIZE = 1.0f;
	// タイトル画像Y座標調整値
	static constexpr int TITLE_IMG_ADJUST_Y = 100.0f;

	// フォントのサイズ
	static constexpr float FONT_SIZE = 30.0f;
	// フォントの太さ
	static constexpr float FONT_THICKNESS = 30.0f;
	// 選択リストの最大値
	static constexpr int LIST_MAX = static_cast<int>(LIST::MAX);
	// フォントの色
	static constexpr int FONT_COLOR = 0xffffff;

	// ボタンサイズ
	static constexpr float BUTTON_WIDTH = 300.0f;
	static constexpr float BUTTON_HEIGHT = 60.0f;
	// 先頭ボタン中心のY座標オフセット
	static constexpr float BUTTON_CENTER_OFFSET_Y = 200.0f;
	// ボタン同士のY座標間隔
	static constexpr float BUTTON_Y_INTERVAL = 70.0f;

	// UIカーソル画像サイズ
	static constexpr float SELECT_IMG_SIZE = 0.2f;

	// コントローラのデットゾーン
	static constexpr float STICK_DEAD_ZONE = 0.5f;

	// 炎の輪エフェクトの配置座標・回転・スケール
	static constexpr VECTOR FIRE_RING_POS = { 0.0f, 65.0f, 0.0f };
	static constexpr VECTOR FIRE_RING_ROT = { 0.0f, 0.0f, 0.0f };
	static constexpr VECTOR FIRE_RING_SCALE = { 36.0f, 36.0f, 36.0f };

	// UI管理
	std::unique_ptr<UIManager> uiManager_;

	//ポーズリストの選択  
	int selectIndex_;

	// 選択されているかの判定
	bool isHovered;

	// スティック入力の判定
	bool isStickInput_;

	// 炎の輪エフェクトの再生管理ハンドル
	int fireRingHandle_;

	// UI一括登録
	void RegisterTitleUIs(void);

	// 選択カーソルUI位置更新
	void UpdateCursorPos(void);

	// 選択リスト  
	std::wstring pasueList_[LIST_MAX] =
	{
		L"GAME START",	// 続ける
		L"QUIT",		// ゲームの終了  
	};
};
