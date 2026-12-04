#include "pch.h"
#include "../../Object/Actor/Weapon/WeaponBase.h"
#include "../../Object/Actor/Weapon/WeaponSaw.h"
#include "../../Object/Actor/Weapon/WeaponShield.h"
#include "../../Object/Actor/Weapon/WeaponSword.h"
#include "../Common/EditorManager.h"
#include "WeaponManager.h"

namespace
{
	constexpr const wchar_t* JSON_WEAPON_DATA_NAME = L"WeaponData";
}

WeaponManager::WeaponManager(void){}

void WeaponManager::Add(
	WeaponBase::WEAPON_TYPE weaponType,
	const Transform& followTransform, int followFrameId)
{
	// 武器生成
	std::unique_ptr<WeaponBase> newWeapon = CreateWeapon(weaponType, followTransform, followFrameId);

	// 生成に失敗した場合は追加しない
	if (!newWeapon) return;

	// 武器を管理配列に追加
	weapons_.push_back(std::move(newWeapon));
}

void WeaponManager::Load(void)
{
	for (const auto& weapon : weapons_)
	{
		if (weapon) weapon->Load();
	}
}

void WeaponManager::LoadEnd(void)
{
	for (const auto& weapon : weapons_)
	{
		if (weapon) weapon->LoadEnd();
	}

#ifdef _DEBUG
	EditorManager::GetInstance().RegisterObject({
		"Weapon",
		JSON_WEAPON_DATA_NAME,
		[this]() {
			for (const auto& weapon : weapons_)
			{
				if (weapon) weapon->ApplyJson();
			}
		},
		nullptr
	});
#endif
}

void WeaponManager::Update(void)
{
	for (const auto& weapon : weapons_)
	{
		if (weapon) weapon->Update();
	}
}

void WeaponManager::Draw(void)
{
	for (const auto& weapon : weapons_)
	{
		if (weapon) weapon->Draw();
	}
}

void WeaponManager::Release(void)
{
	for (const auto& weapon : weapons_)
	{
		if (weapon) weapon->Release();
	}
	weapons_.clear();
}

void WeaponManager::SetCollider(void)
{
	for (const auto& weapon : weapons_)
	{
		if (weapon) weapon->SetCollider();
	}
}

void WeaponManager::SetCollider(WeaponBase::WEAPON_TYPE type)
{
	for (const auto& weapon : weapons_)
	{
		if (weapon && weapon->GetWeaponType() == type)
		{
			weapon->SetCollider();
		}
	}
}

void WeaponManager::ClearCollider(void)
{
	for (const auto& weapon : weapons_)
	{
		if (weapon) weapon->ClearCollider();
	}
}

void WeaponManager::ClearCollider(WeaponBase::WEAPON_TYPE type)
{
	for (const auto& weapon : weapons_)
	{
		if (weapon && weapon->GetWeaponType() == type)
		{
			weapon->ClearCollider();
		}
	}
}

std::unique_ptr<WeaponBase> WeaponManager::CreateWeapon(
	WeaponBase::WEAPON_TYPE type, const Transform& followTransform, int followFrameId)
{
	switch (type)
	{
	case WeaponBase::WEAPON_TYPE::SAW:
		return std::make_unique<WeaponSaw>(type, followTransform, followFrameId);
	case WeaponBase::WEAPON_TYPE::SHIELD:
		return std::make_unique<WeaponShield>(type, followTransform, followFrameId);
	case WeaponBase::WEAPON_TYPE::SWORD:
		return std::make_unique<WeaponSword>(type, followTransform, followFrameId);
	case WeaponBase::WEAPON_TYPE::GAN:
	default:
		return nullptr;
	}
}
