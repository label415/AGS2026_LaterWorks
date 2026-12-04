#pragma once
#include "UIBase.h"

class ItemBoxUI : public UIBase
{
public:

	// 最大透過度
	static constexpr int MAX_ALPHA = 255;

	// デフォルト文字色（白）
	static constexpr int DEFAULT_TEXT_COLOR = 0xffffff;

	// コンストラクタ
	ItemBoxUI(
		int boxImg,
		int itemImg,
		int fontHandle,
		Vector2F pos,
		Vector2F boxScale = { 1.0f, 1.0f },
		Vector2F itemScale = { 1.0f, 1.0f },
		Vector2F textOffset = { 45.0f, 25.0f },
		int initCount = 0,
		int textColor = DEFAULT_TEXT_COLOR,
		int alpha = MAX_ALPHA);

	// デストラクタ
	~ItemBoxUI(void) override = default;

	// 更新
	void Update(void) override;

	// 描画
	void Draw(void) override;

	// 解放
	void Release(void) override;

	// アイテム画像設定・取得
	void SetItemImg(int itemImg) { itemImg_ = itemImg; }
	int GetItemImg(void) const { return itemImg_; }

	// アイテム描画スケール設定・取得
	void SetItemScale(Vector2F itemScale) { itemScale_ = itemScale; }
	Vector2F GetItemScale(void) const { return itemScale_; }

	// 個数取得コールバックをバインドする
	void BindCount(std::function<int(void)> countGetter);

	// 所持数設定・取得
	void SetCount(int count) { count_ = (std::max)(0, count); }
	int GetCount(void) const { return count_; }

	// 文字色設定・取得
	void SetTextColor(int color) { textColor_ = color; }
	int GetTextColor(void) const { return textColor_; }

	// 透過度設定・取得(0～255)
	void SetAlpha(int alpha);
	int GetAlpha(void) const { return alpha_; }

private:

	// 個数テキストの影色（黒）
	static constexpr int SHADOW_COLOR = 0x000000;

	// 個数テキストの影オフセット
	static constexpr float SHADOW_OFFSET = 2.0f;

	// アイテム画像のハンドルID
	int itemImg_;

	// フォントハンドルID
	int fontHandle_;

	// アイテム画像の描画スケール
	Vector2F itemScale_;

	// 個数表示のボックス中心からのオフセット
	Vector2F textOffset_;

	// 表示個数
	int count_;

	// 文字色
	int textColor_;

	// 描画透過度
	int alpha_;

	// 個数取得コールバック
	std::function<int(void)> countGetter_;

	// 指定画像を中心基準・指定スケールで描画する
	void DrawCenteredGraph(int imgHandle, const Vector2F& scale) const;
};