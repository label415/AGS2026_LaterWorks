#include <string>
#include <DxLib.h>
#include "../../Manager/Common/ResourceManager.h"
#include "../../UI/FontUI.h"
#include "../../Application.h"
#include "Loading.h"

// リソース名
namespace
{
	// フォント
	constexpr const wchar_t* FONT_RESOURCE_NAME = L"KazukiReiwa";
}

Loading::Loading(void)
	: loadTimer_(0)
	, isLoading_(false)
	, fontUI_(nullptr)
{
}

Loading::~Loading(void) = default;

void Loading::Load(void)
{
	// 描画位置を計算してFontUIを生成
	const Vector2F pos = {
		Application::ASPECT_RATIO.x - FONT_ADJUST.x,
		Application::ASPECT_RATIO.y - FONT_ADJUST.y
	};

	// フォントリソースを取得してFontUIを生成
	auto fontHandle = ResourceManager::GetInstance()
		.LoadFont(FONT_RESOURCE_NAME, FONT_SIZE, FONT_THICKNESS);
	fontUI_ = std::make_unique<FontUI>(fontHandle, LOADING_TEXT, pos, FONT_COLOR);
}

void Loading::Update(void)
{
	if (!isLoading_)return;

	loadTimer_++;

	// ロード中のドットアニメーションを更新
	if (fontUI_)
	{
		int dotCount = (loadTimer_ / DOT_ANIM_INTERVAL) % DOT_ANIM_CYCLE;
		std::wstring text =
			std::wstring(LOADING_TEXT) + std::wstring(dotCount, L'.');
		fontUI_->SetText(text);
		fontUI_->Update();
	}

	// 読込中のものがなくなったら or 最低ロード時間経過
	if (GetASyncLoadNum() == 0 && loadTimer_ >= MIN_LOAD_TIME)
	{
		loadTimer_ = 0;
		isLoading_ = false;
	}
}

void Loading::Draw(void)
{
	if (!isLoading_)return;

	// ロード中の文字列を描画
	if (fontUI_)
	{
		fontUI_->Draw();
	}
}

void Loading::Release(void)
{
	if (fontUI_)
	{
		fontUI_->Release();
	}
}

void Loading::StartAsyncLoad(void)
{
	isLoading_ = true;
	loadTimer_ = 0;

	// 非同期読み込み開始
	SetUseASyncLoadFlag(true);
}

void Loading::EndAsyncLoad(void)
{
	// 非同期読み込み終了
	SetUseASyncLoadFlag(false);
}