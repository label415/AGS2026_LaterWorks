#include "pch.h"
#include "../Application.h"
#include "../Manager/Common/EffectManager.h"
#include "../Manager/Common/InputManager.h"
#include "../Manager/Common/ResourceManager.h"
#include "../Manager/Common/SceneManager.h"
#include "../Manager/Common/SoundManager.h"
#include "../Object/Camera.h"
#include "../UI/ButtonUI.h"
#include "../UI/FontUI.h"
#include "../UI/ImageUI.h"
#include "TitleScene.h"

// リソース名・UI識別ID
namespace
{
	// フォント
	constexpr const wchar_t* FONT_RESOURCE_NAME = L"KazukiReiwa";
	// タイトル画像
	constexpr const wchar_t* IMG_TITLE_NAME = L"ImgTitle";
	// 選択カーソルUI
	constexpr const wchar_t* IMG_SELECTION_CURSOR_NAME = L"ImgSelectionCursor";

	constexpr int UI_ID_TITLE_IMAGE = 0;
	constexpr int UI_ID_CURSOR = 1;
	constexpr int UI_ID_BUTTON_START = 2;
}

TitleScene::TitleScene(void)
	: selectIndex_(0)
	, isHovered(true)
	, isStickInput_(false)
	, fireRingHandle_(-1)
{
}

void TitleScene::Load(void)
{
	uiManager_ = std::make_unique<UIManager>();
	RegisterTitleUIs();
}

void TitleScene::LoadEnd(void)
{
	// タイトル画面用の固定カメラに戻す
	if (auto camera = sceMng_.GetCamera())
	{
		camera->ChangeMode(Camera::MODE::FIXED_POINT);
	}

	// 炎の輪エフェクトをループ再生開始
	fireRingHandle_ = EffectManager::GetInstance().PlayEffect(
		EffectManager::EFFECT_ID::FIRE_RING,
		FIRE_RING_POS,
		FIRE_RING_ROT,
		FIRE_RING_SCALE,
		true);

	// マウス入力有効
	InputManager::GetInstance().SetMouseFlage(true);

	// BGM再生
	sonMng_.PlaySoundId(SoundManager::SOUND_ID::BGM_TITLE, true);
}

void TitleScene::Update(void)
{
	// エフェクト更新
	EffectManager::GetInstance().Update();

	// UI更新（各ボタンのホバー判定等を更新）
	if (uiManager_)
	{
		uiManager_->Update();
	}

	// 入力管理インスタンスを取得
	auto& ins = InputManager::GetInstance();

	// マウス判定（ボタンUI側で判定したホバー結果を参照）
	if (uiManager_)
	{
		for (int i = 0; i < LIST_MAX; ++i)
		{
			const auto* btn = dynamic_cast<const ButtonUI*>(
				uiManager_->FindUI(UI_ID_BUTTON_START + i));
			if (btn && btn->IsHovered())
			{
				ins.SetMouseFlage(true);
				selectIndex_ = i;
				isHovered = true;
				break;
			}
		}
	}

	// パッド入力
	auto pad = ins.GetJPadInputState(InputManager::JOYPAD_NO::PAD1);
	float stickZ = ins.GetDirectionXZAKey(pad.AKeyLX, pad.AKeyLY).z;
	int dirY = (stickZ > STICK_DEAD_ZONE) ? -1 : (stickZ < -STICK_DEAD_ZONE) ? 1 : 0;

	// スティック入力があった場合、選択インデックスを更新
	if (dirY != 0)
	{
		ins.SetMouseFlage(false);

		if (!isStickInput_)
		{
			selectIndex_ = (selectIndex_ + dirY + LIST_MAX) % LIST_MAX;
			isStickInput_ = isHovered = true;
		}
	}
	else
	{
		isStickInput_ = false;
	}

	// カーソルUI位置・ボタン選択状態を同期
	UpdateCursorPos();

	// 決定入力があり、かつ選択中のUIが表示されている時
	bool isDecide = ins.IsTrgMouseLeft()
		|| ins.IsPadBtnNew(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::DOWN);

	if (isDecide && isHovered && uiManager_)
	{
		if (auto* btn = dynamic_cast<ButtonUI*>(
			uiManager_->FindUI(UI_ID_BUTTON_START + selectIndex_)))
		{
			btn->InvokeClick();
			return;
		}
	}
}

void TitleScene::Draw(void)
{
	// 炎の輪エフェクト描画
	EffectManager::GetInstance().Draw();

	// UI描画
	if (uiManager_)
	{
		uiManager_->Draw();
	}
}

void TitleScene::DrawDebug(void)
{
#ifdef _DEBUG
	if (uiManager_)
	{
		uiManager_->DrawDebug();
	}
#endif
}

void TitleScene::Release(void)
{
	// 炎の輪エフェクト停止
	if (fireRingHandle_ != -1)
	{
		EffectManager::GetInstance().Stop(fireRingHandle_);
		fireRingHandle_ = -1;
	}

	// UI管理解放
	if (uiManager_)
	{
		uiManager_->Release();
	}
}

void TitleScene::RegisterTitleUIs(void)
{
	if (!uiManager_) return;

	uiManager_->Release();

	// リソース読み込み
	const int pauseFont = resMng_.LoadFont(
		FONT_RESOURCE_NAME,
		static_cast<int>(FONT_SIZE),
		static_cast<int>(FONT_THICKNESS));
	const int titleImg = resMng_.Load(IMG_TITLE_NAME).handleId_;
	const int selectImg = resMng_.Load(IMG_SELECTION_CURSOR_NAME).handleId_;

	// タイトル画像UI
	const Vector2F titlePos = {
		static_cast<float>(Application::HALF_SCREEN_SIZE.x),
		static_cast<float>(Application::HALF_SCREEN_SIZE.y - TITLE_IMG_ADJUST_Y)
	};
	uiManager_->Add(
		UI_ID_TITLE_IMAGE,
		std::make_unique<ImageUI>(titleImg, titlePos, Vector2F{ TITLE_IMG_SIZE, TITLE_IMG_SIZE }));

	// 選択カーソル画像UI
	const Vector2F cursorInitPos = {
		static_cast<float>(Application::HALF_SCREEN_SIZE.x),
		static_cast<float>(Application::HALF_SCREEN_SIZE.y)
	};
	uiManager_->Add(
		UI_ID_CURSOR,
		std::make_unique<ImageUI>(selectImg, cursorInitPos, Vector2F{ SELECT_IMG_SIZE, SELECT_IMG_SIZE }));

	// 選択ボタンUI群
	for (int i = 0; i < LIST_MAX; ++i)
	{
		const Vector2F buttonPos = {
			static_cast<float>(Application::HALF_SCREEN_SIZE.x),
			(static_cast<float>(Application::ASPECT_RATIO.y - BUTTON_CENTER_OFFSET_Y) + (BUTTON_Y_INTERVAL * i))
		};

		auto button = std::make_unique<ButtonUI>(
			buttonPos,
			Vector2F{ BUTTON_WIDTH, BUTTON_HEIGHT });

		button->SetLabel(
			pauseFont,
			pasueList_[i],
			FONT_COLOR,
			FontUI::ALIGN::CENTER);

		if (i == static_cast<int>(LIST::始める))
		{
			button->SetOnClick([this](void)
			{
				sceMng_.ChangeScene(SceneManager::SCENE_ID::GAME);
			});
		}
		else if (i == static_cast<int>(LIST::ゲーム終了))
		{
			button->SetOnClick([](void)
			{
				Application::GetInstance().SetIsEnd();
			});
		}

		uiManager_->Add(UI_ID_BUTTON_START + i, std::move(button));
	}

	UpdateCursorPos();
}

void TitleScene::UpdateCursorPos(void)
{
	if (!uiManager_) return;

	uiManager_->SetActive(UI_ID_CURSOR, isHovered);

	for (int i = 0; i < LIST_MAX; ++i)
	{
		auto* btn = dynamic_cast<ButtonUI*>(uiManager_->FindUI(UI_ID_BUTTON_START + i));
		if (!btn) continue;

		const bool selected = (isHovered && i == selectIndex_);
		btn->SetSelected(selected);
		if (selected)
		{
			uiManager_->SetPos(UI_ID_CURSOR, btn->GetCenterPos());
		}
	}
}