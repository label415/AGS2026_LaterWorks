#include <DxLib.h>
#include "../Application.h"
#include "../Manager/Common/InputManager.h"
#include "../Manager/Common/ResourceManager.h"
#include "../Manager/Common/SceneManager.h"
#include "../Manager/Common/SoundManager.h"
#include "TitleScene.h"

// リソース名
namespace
{
	// フォント
	constexpr const wchar_t* FONT_RESOURCE_NAME = L"KazukiReiwa";
	// タイトル画像
	constexpr const wchar_t* IMG_TITLE_NAME = L"ImgTitle";
	// 選択カーソルUI
	constexpr const wchar_t* IMG_SELECTION_CURSOR_NAME = L"ImgSelectionCursor";
}

TitleScene::TitleScene(void)
	: selectIndex_(0)
	, isHovered(true)
	, isStickInput_(false)
{
}

void TitleScene::Load(void)
{
	// フォントのロード
	pauseFont_ = resMng_.LoadFont(
		FONT_RESOURCE_NAME,
		static_cast<int>(FONT_SIZE),
		static_cast<int>(FONT_THICKNESS));

	// 画像のロード
	titleImg_ = resMng_.Load(IMG_TITLE_NAME).handleId_;
	selectImg_ = resMng_.Load(IMG_SELECTION_CURSOR_NAME).handleId_;

	// 各UIコライダー生成
	for (int i = 0; i < LIST_MAX; ++i)
	{
		uiBoxs_[i] = std::make_unique<ColliderBox2D>(
			ColliderBase2D::TAG::UI,
			Vector2F(
				Application::HALF_SCREEN_SIZE.x - BOX_ADJUST_X,
				(Application::HALF_SCREEN_SIZE.y + BOX_ADJUST_Y) + (BOX_Y_INTERVAL * i)),
			BOX_WIDTH, BOX_HEIGHT);
	}
}

void TitleScene::LoadEnd(void)
{
	// BGM再生
	sonMng_.PlaySoundId(SoundManager::SOUND_ID::BGM_TITLE, true);
}

void TitleScene::Update(void)
{
	// 入力管理インスタンスを取得
	auto& ins = InputManager::GetInstance();

	// マウス判定
	Vector2 mPos = ins.GetMousePos();
	for (int i = 0; i < LIST_MAX; ++i)
	{
		if (uiBoxs_[i] && uiBoxs_[i]->Contains(mPos.x, mPos.y))
		{
			ins.SetMouseFlage(true);
			selectIndex_ = i;
			isHovered = true;
			break;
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

	// シーン遷移
	bool isDecide = ins.IsTrgMouseLeft()
		|| ins.IsPadBtnNew(InputManager::JOYPAD_NO::PAD1, InputManager::JOYPAD_BTN::DOWN);

	// 決定入力があり、かつ選択中のUIが表示されている時
	if (isDecide && isHovered)
	{
		// 選択肢に応じてシーン遷移またはアプリ終了
		if (selectIndex_ == static_cast<int>(LIST::始める))
		{
			sceMng_.ChangeScene(SceneManager::SCENE_ID::GAME);
		}
		else if (selectIndex_ == static_cast<int>(LIST::ゲーム終了))
		{
			Application::GetInstance().SetIsEnd();
		}
	}
}

void TitleScene::Draw(void)
{
	// タイトル画像
	DrawRotaGraph(
		Application::HALF_SCREEN_SIZE.x,
		Application::HALF_SCREEN_SIZE.y - TITLE_IMG_ADJUST_Y,
		TITLE_IMG_SIZE, 0.0f, titleImg_, true);

	// カーソル画像
	if (isHovered && uiBoxs_[selectIndex_])
	{
		float centerY =
			uiBoxs_[selectIndex_]->Top()
			+ (uiBoxs_[selectIndex_]->Bottom()
				- uiBoxs_[selectIndex_]->Top()) * SELECT_IMG_ADJUST_Y;

		DrawRotaGraph(
			Application::HALF_SCREEN_SIZE.x,
			static_cast<int>(centerY),
			SELECT_IMG_SIZE, 0.0f, selectImg_, true
		);
	}

	// 文字とコライダー描画
	for (int i = 0; i < LIST_MAX; ++i)
	{
		// 文字描画
		int strW = GetDrawStringWidthToHandle(pasueList_[i].c_str(), -1, pauseFont_);
		int posX = static_cast<int>(Application::ASPECT_RATIO.x - strW) / FONT_ADJUST_X;
		int posY = static_cast<int>(
			(Application::HALF_SCREEN_SIZE.y + FONT_ADJUST_Y) + (FONT_INTERVAL * i));

		DrawFormatStringToHandle(
			posX, posY,
			FONT_COLOR,
			pauseFont_,
			pasueList_[i].c_str());

	}
}

void TitleScene::DrawDebug(void)
{
#ifdef _DEBUG
	for (const auto& box : uiBoxs_)
	{
		if (box)
		{
			box->Draw();
		}
	}
#endif
}

void TitleScene::Release(void)
{
	// フォントハンドル削除
	pauseFont_ = -1;
}