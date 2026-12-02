#pragma once
#include <Windows.h>
#include "../Template/Singleton.h"

class ImGuiWrapper : public Singleton<ImGuiWrapper>
{
	friend class Singleton<ImGuiWrapper>;

public:

	// 初期化
	void Init(void);

	// 更新
	void Update(void);

	// 描画
	void Draw(void);

	// 解放
	void Release(void);

private:

	// WM_SYSCOMMAND下位4ビットマスク
	static constexpr WPARAM SYSCOMMAND_MASK = 0xfff0;

	// ウインドウプロージャ
	static LRESULT CALLBACK WndProc(
		HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

	// デフォルトコンストラクタをprivateにして、
	// 外部から生成できない様にする
	ImGuiWrapper(void) = default;

	// コピーコンストラクタも同様
	ImGuiWrapper(const ImGuiWrapper&) = delete;

	// デストラクタも同様
	~ImGuiWrapper(void) override = default;

	// マウス入力の更新
	void UpdateInputMouse(void);

	// 新規フレームの開始準備
	void UpdateNewFrame(void);

};

