#include "pch.h"
#include "../Manager/Common/EditorManager.h"
#include "../Manager/Common/InputManager.h"
#include "../Manager/Common/SceneManager.h"
#include "DebugScene.h"

DebugScene::DebugScene(void){}

void DebugScene::Load(void){}

void DebugScene::LoadEnd(void)
{
	// ImGui操作のためマウスカーソルを表示・自由移動モードにする
	auto& ins = InputManager::GetInstance();
	ins.SetMouseFlage(true);
}

void DebugScene::Update(void)
{
	// 入力管理インスタンスを取得
	auto& ins = InputManager::GetInstance();
	bool isClose = ins.IsTrgDown(KEY_INPUT_2)
		|| ins.IsPadBtnNew(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::TOP);

	// デバッグシーン解放
	if (isClose)
	{
		sceMng_.PopScene();
		return;
	}
}

void DebugScene::Draw(void)
{
#ifdef _DEBUG
	// 重ねているシーンの当たり判定を描画
	if (EditorManager::GetInstance().GetIsDrawCollider())
	{
		sceMng_.DrawSceneDebug();
	}

	// 統合エディタのGUI更新・描画
	EditorManager::GetInstance().UpdateGui();
#endif
}

void DebugScene::Release(void)
{
	// デバッグシーン前のマウスモードに戻す
	InputManager::GetInstance().SetMouseFlage(false);
}
