#pragma once
#include "../Object/Common/Collider2D/ColliderBase2D.h"
#include "FontUI.h"
#include "UIBase.h"

class ButtonUI : public UIBase
{
public:

	// 最大透過度
	static constexpr int MAX_ALPHA = 255;

	// コンストラクタ
	ButtonUI(
		Vector2F pos,
		Vector2F size,
		int img = -1,
		std::unique_ptr<ColliderBase2D> collider = nullptr,
		int alpha = MAX_ALPHA);

	// デストラクタ
	~ButtonUI(void) override = default;

	// 更新
	void Update(void) override;

	// 描画
	void Draw(void) override;

	// 解放
	void Release(void) override;

	// ボタン中心座標を設定（当たり判定・フォント座標も同期）
	void SetPos(Vector2F pos) override;

	// ボタンサイズを設定（当たり判定サイズ・位置も同期）
	void SetSize(Vector2F size) override;

	// 当たり判定を設定
	void SetCollider(std::unique_ptr<ColliderBase2D> collider);

	// 当たり判定を取得
	ColliderBase2D* GetCollider(void) const { return collider_.get(); }

	// 指定座標がボタンの当たり判定内に含まれるか
	bool Contains(const Vector2F& pos) const;
	bool Contains(float px, float py) const;

	// 当たり判定の中心座標を取得
	Vector2F GetCenterPos(void) const;

	// 当たり判定のデバッグ描画
	void DrawCollider(void) const;

	// ラベル(FontUI)を設定・取得（座標は当たり判定の中心座標を使用）
	void SetLabel(
		int fontHandle,
		const std::wstring& text,
		int color = FontUI::DEFAULT_COLOR,
		FontUI::ALIGN align = FontUI::ALIGN::CENTER,
		int alpha = FontUI::MAX_ALPHA);
	FontUI* GetLabel(void) const { return label_.get(); }

	// 押下時コールバックを設定・実行
	void SetOnClick(std::function<void(void)> onClick);
	void InvokeClick(void);

	// ホバー・選択状態
	bool IsHovered(void) const { return isHovered_; }
	void SetSelected(bool selected) { isSelected_ = selected; }
	bool IsSelected(void) const { return isSelected_; }

	// 透過度設定・取得(0～255)
	void SetAlpha(int alpha);
	int GetAlpha(void) const { return alpha_; }

private:

	// 2D当たり判定
	std::unique_ptr<ColliderBase2D> collider_;

	// ボタン内テキスト表示用FontUI
	std::unique_ptr<FontUI> label_;

	// 押下時コールバック
	std::function<void(void)> onClick_;

	// 描画透過度
	int alpha_;

	// マウスホバー中か
	bool isHovered_;

	// 選択中か
	bool isSelected_;

	// 当たり判定・フォント座標をボタン中心座標へ同期する
	void SyncLayout(void);

};
