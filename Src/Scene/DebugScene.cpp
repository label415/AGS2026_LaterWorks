#include "../Libs/ImGuiWrapper.h"
#include "../Manager/Common/EditorManager.h"
#include "../Manager/Common/InputManager.h"
#include "../Manager/Common/SceneManager.h"
#include "DebugScene.h"

DebugScene::DebugScene(void)
{
}

DebugScene::~DebugScene(void)
{
}

void DebugScene::Load(void)
{
}

void DebugScene::LoadEnd(void)
{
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

void DebugScene::UpdateGui(void)
{
#ifdef _DEBUG
	// 統合エディタのGUI更新・描画
	EditorManager::GetInstance().UpdateGui();
#endif
}

void DebugScene::Draw(void)
{
	// コライダーのデバッグ描画は CollisionManager を所有する GameScene 側で行う
}

void DebugScene::Release(void)
{
}
