#include <DxLib.h>
#include "Common/FpsController.h"
#include "Libs/ImGuiWrapper.h"
#include "Manager/Common/EditorManager.h"
#include "Manager/Common/EffectManager.h"
#include "Manager/Common/InputManager.h"
#include "Manager/Common/ResourceManager.h"
#include "Manager/Common/SceneManager.h"
#include "Manager/Common/SoundManager.h"
#include "Manager/Game/CollisionManager.h"
#include "Manager/Game/UiManager.h"
#include "Application.h"

// ファイルパス
const std::wstring Application::PATH_IMAGE = L"Data/Image/";
const std::wstring Application::PATH_MODEL = L"Data/Model/";
const std::wstring Application::PATH_EFFECT = L"Data/Effect/";
const std::wstring Application::PATH_FONT = L"Data/Font/";
const std::wstring Application::PATH_JSON = L"Data/JSON/";
const std::wstring Application::PATH_SOUND = L"Data/Sound/";

bool Application::Init(void)
{
	// アプリケーションの初期設定
	SetWindowText(L"HOT SOULS");

	// ウィンドウサイズ
	SetGraphMode(ASPECT_RATIO.x, ASPECT_RATIO.y, COLOR_BIT);
	ChangeWindowMode(true);
	SetMultiThreadFlag(true);
	// FPS制御初期化
	fpsController_ = std::make_unique<FpsController>(FRAME_RATE);

	// DxLibの初期化
	SetUseDirect3DVersion(DX_DIRECT3D_11);
	if (DxLib_Init() == -1)
	{
		return false;
	}

	// 乱数のシード値を設定する
	DATEDATA date;

	// 現在時刻を取得する
	GetDateTime(&date);

	// 乱数の初期値を設定する
	// 設定する数値によって、ランダムの出方が変わる
	SRand(date.Year + date.Mon + date.Day + date.Hour + date.Min + date.Sec);

	// 各インスタンス生成
	InputManager::CreateInstance();
	ResourceManager::CreateInstance();
	SoundManager::CreateInstance();
	EffectManager::CreateInstance();
	ImGuiWrapper::CreateInstance();
	EditorManager::CreateInstance();
	SceneManager::CreateInstance();

	// 各インスタンス初期化
	InputManager::GetInstance().Init();
	ResourceManager::GetInstance().Init();
	SoundManager::GetInstance().Init();
	EffectManager::GetInstance().Init();
	ImGuiWrapper::GetInstance().Init();
	SceneManager::GetInstance().Init();

	return true;
}

void Application::Run(void)
{
	//インスタンス取得
	InputManager& inputManager = InputManager::GetInstance();
	ImGuiWrapper& imGuiWrapper = ImGuiWrapper::GetInstance();
	SceneManager& sceneManager = SceneManager::GetInstance();

	// ゲームループ
	while (ProcessMessage() == 0 && !isGameEnd_)
	{
		// 入力更新処理
		inputManager.Update();

		//GUI更新処理
		imGuiWrapper.Update();

		// シーン更新処理
		sceneManager.Update();

		// シーン描画処理
		sceneManager.Draw();

		// GUI描画処理
		imGuiWrapper.Draw();

		RenderVertex();

		ScreenFlip();

		// 理想FPS経過待ち
		fpsController_->Wait();
	}
}

bool Application::Release(void)
{
	// 各インスタンス解放処理
	EditorManager::GetInstance().Release();
	InputManager::GetInstance().Release();
	SceneManager::GetInstance().Release();
	EffectManager::GetInstance().Release();
	SoundManager::GetInstance().Release();
	ResourceManager::GetInstance().Reset();
	ResourceManager::GetInstance().Release();
	ImGuiWrapper::GetInstance().Release();

	// 各インスタンス破棄
	InputManager::GetInstance().Destroy();
	EditorManager::GetInstance().Destroy();
	SceneManager::GetInstance().Destroy();
	SoundManager::GetInstance().Destroy();
	EffectManager::GetInstance().Destroy();
	ResourceManager::GetInstance().Destroy();
	ImGuiWrapper::GetInstance().Destroy();

	// DxLib終了
	if (DxLib_End() == -1)
	{
		return false;
	}

	return true;
}

Application::Application(void)
	:
	isGameEnd_(false)
{
}

void Application::SetIsEnd(void)
{
	//ゲーム終了
	isGameEnd_ = true;
}

