#pragma once
#include <map>
#include <memory>
#include <vector>
#include "../../Template/Vector2Template.h"
#include "../../UI/UIBase.h"

class ColliderBase2D;

class UIManager
{
public:

	// コンストラクタ
	UIManager(void) = default;

	// デストラクタ
	~UIManager(void) = default;

	// UIを追加登録する
	void Add(std::unique_ptr<UIBase> ui);

	// 識別ID付きでUIを追加登録する
	void Add(int id, std::unique_ptr<UIBase> ui);

	// 登録中の全UIを更新する
	void Update(void);

	// 登録中の全UIを描画する
	void Draw(void);

	// 登録中の全UIの当たり判定を描画する
	void DrawDebug(void) const;

	// 登録中の全UIを解放・破棄する
	void Release(void);

	// 指定IDのUIの有効・無効を設定する
	void SetActive(int id, bool active);

	// 指定IDのUIの座標を設定する
	void SetPos(int id, Vector2F pos);

	// 指定IDのUIの画像ハンドルを設定する
	void SetImg(int id, int img);

	// 指定IDのUIの透過度を設定する
	void SetAlpha(int id, int alpha);

	// 指定IDのUIに当たり判定を設定する
	void SetCollider(int id, std::unique_ptr<ColliderBase2D> collider);

	// 指定IDのUIの当たり判定を取得する
	ColliderBase2D* GetCollider(int id) const;

	// 指定IDのUIの当たり判定内に指定座標が含まれるか判定する
	bool Contains(int id, const Vector2F& pos) const;

	// 指定IDのUIを取得する
	UIBase* FindUI(int id) const;

private:

	// 管理中の全UI
	std::vector<std::unique_ptr<UIBase>> uis_;

	// 識別IDからUIを引くための参照マップ
	std::map<int, UIBase*> idMap_;

};
