#include "pch.h"
#include "../../UI/BarUI.h"
#include "../../UI/BillboardUI.h"
#include "../../UI/ButtonUI.h"
#include "../../UI/FontUI.h"
#include "../../UI/ImageUI.h"
#include "../../UI/ItemBoxUI.h"
#include "../../UI/UIBase.h"
#include "UiManager.h"

void UIManager::Add(std::unique_ptr<UIBase> ui)
{
	// 有効なUIインスタンスを管理配列へ追加する
	if (!ui)return;
	uis_.push_back(std::move(ui));
}

void UIManager::Add(int id, std::unique_ptr<UIBase> ui)
{
	// 識別IDマップへ参照を登録した上で管理配列へ所有権を移す
	if (!ui)return;
	idMap_[id] = ui.get();
	uis_.push_back(std::move(ui));
}

void UIManager::Update(void)
{
	// 管理している全UIを一括更新する
	for (const auto& ui : uis_)
	{
		if (ui)
		{
			ui->Update();
		}
	}
}

void UIManager::Draw(void)
{
	// 管理している全UIを登録順に一括描画する
	for (const auto& ui : uis_)
	{
		if (ui)
		{
			ui->Draw();
		}
	}
}

void UIManager::DrawDebug(void) const
{
#ifdef _DEBUG
	for (const auto& ui : uis_)
	{
		if (const auto* buttonUI = dynamic_cast<const ButtonUI*>(ui.get()))
		{
			buttonUI->DrawCollider();
		}
	}
#endif
}

void UIManager::Release(void)
{
	// 管理している全UIの解放処理を実行してからコンテナを空にする
	for (const auto& ui : uis_)
	{
		if (ui)
		{
			ui->Release();
		}
	}
	idMap_.clear();
	uis_.clear();
}

void UIManager::SetActive(int id, bool active)
{
	// 指定IDのUIが存在すれば表示有効状態を切り替える
	UIBase* ui = FindUI(id);
	if (ui)
	{
		ui->SetActive(active);
	}
}

void UIManager::SetPos(int id, Vector2F pos)
{
	// 指定IDのUIが存在すれば描画座標を更新する
	UIBase* ui = FindUI(id);
	if (ui)
	{
		ui->SetPos(pos);
	}
}

void UIManager::SetImg(int id, int img)
{
	// 指定IDのUIが存在すれば画像ハンドルを差し替える
	UIBase* ui = FindUI(id);
	if (ui)
	{
		ui->SetImg(img);
	}
}

void UIManager::SetAlpha(int id, int alpha)
{
	// 指定IDのUIが透過度設定に対応していれば透過度を更新する
	UIBase* ui = FindUI(id);
	if (auto* imageUI = dynamic_cast<ImageUI*>(ui))
	{
		imageUI->SetAlpha(alpha);
	}
	else if (auto* fontUI = dynamic_cast<FontUI*>(ui))
	{
		fontUI->SetAlpha(alpha);
	}
	else if (auto* billboardUI = dynamic_cast<BillboardUI*>(ui))
	{
		billboardUI->SetAlpha(alpha);
	}
	else if (auto* barUI = dynamic_cast<BarUI*>(ui))
	{
		barUI->SetAlpha(alpha);
	}
	else if (auto* itemBoxUI = dynamic_cast<ItemBoxUI*>(ui))
	{
		itemBoxUI->SetAlpha(alpha);
	}
	else if (auto* buttonUI = dynamic_cast<ButtonUI*>(ui))
	{
		buttonUI->SetAlpha(alpha);
	}
}

void UIManager::SetCollider(int id, std::unique_ptr<ColliderBase2D> collider)
{
	// 指定IDのボタンUIが存在すれば当たり判定を設定する
	if (auto* buttonUI = dynamic_cast<ButtonUI*>(FindUI(id)))
	{
		buttonUI->SetCollider(std::move(collider));
	}
}

ColliderBase2D* UIManager::GetCollider(int id) const
{
	// 指定IDのボタンUIが保持する当たり判定を返す
	if (const auto* buttonUI = dynamic_cast<const ButtonUI*>(FindUI(id)))
	{
		return buttonUI->GetCollider();
	}
	return nullptr;
}

bool UIManager::Contains(int id, const Vector2F& pos) const
{
	// 指定IDのボタンUIの当たり判定内に指定座標が含まれるか判定する
	if (const auto* buttonUI = dynamic_cast<const ButtonUI*>(FindUI(id)))
	{
		return buttonUI->Contains(pos);
	}
	return false;
}

UIBase* UIManager::FindUI(int id) const
{
	// IDマップからUIを検索して返す
	auto it = idMap_.find(id);
	if (it == idMap_.end())return nullptr;
	return it->second;
}
