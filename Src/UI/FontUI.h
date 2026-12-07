#pragma once
#include "UIBase.h"

class FontUI : public UIBase
{
public:

	// 水平方向の揃え位置
	enum class ALIGN
	{
		LEFT,
		CENTER,
		RIGHT
	};

	// デフォルト色（白）
	static constexpr int DEFAULT_COLOR = 0xffffff;

	// 最大透過度
	static constexpr int MAX_ALPHA = 255;

	// デフォルトフォントリソースキー
	static constexpr const wchar_t* DEFAULT_FONT_KEY = L"KazukiReiwa";

	// コンストラクタ
	FontUI(
		int fontHandle,
		const std::wstring& text,
		Vector2F pos,
		int color = DEFAULT_COLOR,
		ALIGN align = ALIGN::LEFT,
		int alpha = MAX_ALPHA,
		bool isCenterY = false);

	// デストラクタ
	~FontUI(void) override = default;

	// 更新
	void Update(void)override;

	// 描画
	void Draw(void)override;

	// 解放
	void Release(void)override;

	// 表示文字列設定
	void SetText(const std::wstring& text) { text_ = text; }

	// 表示文字列取得
	const std::wstring& GetText(void) const { return text_; }

	// 表示文字列の動的取得関数をバインドする
	void BindText(std::function<std::wstring(void)> textGetter);

	// 文字色設定
	void SetColor(int color) { color_ = color; }

	// 文字色取得
	int GetColor(void) const { return color_; }

	// 揃え位置設定
	void SetAlign(ALIGN align) { align_ = align; }

	// 揃え位置取得
	ALIGN GetAlign(void) const { return align_; }

	// Y軸中央揃え設定・取得
	void SetCenterY(bool isCenterY) { isCenterY_ = isCenterY; }
	bool GetCenterY(void) const { return isCenterY_; }

	// 透過度設定（0～255）
	void SetAlpha(int alpha);

	// 透過度取得
	int GetAlpha(void) const { return alpha_; }

	// フォントハンドル取得
	int GetFontHandle(void) const { return handle_; }

private:

	// 描画文字列
	std::wstring text_;

	// 文字色
	int color_;

	// 水平方向の揃え位置
	ALIGN align_;

	// Y軸中央揃えにするか
	bool isCenterY_;

	// 描画透過度
	int alpha_;

	// リソース管理からフォントを取得するか
	bool useResourceFont_;

	// フォントリソースキー
	std::wstring fontSrc_;


	// 文字列取得コールバック
	std::function<std::wstring(void)> textGetter_;

};
