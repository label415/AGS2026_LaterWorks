#include <cassert>
#include <DxLib.h>
#include <fstream>
#include <unordered_map>
#include "../../Application.h"
#include "../../Libs/nlohmann/json.hpp"
#include "../../Resource/ResourceEffect.h"
#include "../../Resource/ResourceFont.h"
#include "../../Resource/ResourceImage.h"
#include "../../Resource/ResourceJson.h"
#include "../../Resource/ResourceModel.h"
#include "../../Resource/ResourceSound.h"
#include "ResourceManager.h"

// namespaceの省略
using Json = nlohmann::json;

namespace
{
	// 未登録リソース時に返すダミーリソース
	class ResourceDummy final : public ResourceBase
	{
	public:
		ResourceDummy(void) : ResourceBase(TYPE::NONE, L"") {}
		void Load(void) override {}
		void Release(void) override {}
	};
}

// リソース対応マップ 
static const std::unordered_map<ResourceBase::TYPE, std::wstring> RESOURCE_TYPE_MAP =
{
	{ResourceBase::TYPE::IMG, Application::PATH_IMAGE},
	{ResourceBase::TYPE::IMGS, Application::PATH_IMAGE},
	{ResourceBase::TYPE::FONT, Application::PATH_FONT},
	{ResourceBase::TYPE::JSON, Application::PATH_JSON},
	{ResourceBase::TYPE::EFFEKSEER, Application::PATH_EFFECT},
	{ResourceBase::TYPE::MODEL, Application::PATH_MODEL},
	{ResourceBase::TYPE::SOUND, Application::PATH_SOUND},
};

void ResourceManager::Init(void)
{
	// リソース解放
	Release();

	// ローカル変数定義
	ResourceBase::TYPE resoutceType = ResourceBase::TYPE::NONE;
	std::wstring key = L"";
	std::wstring path = L"";

	// JSONファイル読み込み
	std::ifstream ifs((Application::PATH_JSON + L"Resources.json").c_str());

	// 読み込めない場合アサート
	assert(ifs.is_open() && L"ファイルが開けません");

	// データ格納
	Json resourceData = Json::parse(ifs, nullptr, true, true);

	// 各リソース登録
	for (auto& data : resourceData["resource"])
	{
		// 共通情報の格納
		resoutceType = static_cast<ResourceBase::TYPE>(data["type"].get<int>());
		key = Utf8ToWide(data["key"].get<std::string>());
		path = Utf8ToWide(data["path"].get<std::string>());

		std::wstring basePath = L"";
		auto it = RESOURCE_TYPE_MAP.find(resoutceType);
		if (it != RESOURCE_TYPE_MAP.end())
		{
			basePath = it->second;
		}
		std::wstring fullPath = path.empty() ? L"" : basePath + path;

		// リソース登録
		auto res = GetCreatorResource(resoutceType, fullPath);
		resourcesMap_.emplace(key, std::move(res));
	}
}

void ResourceManager::Reset(void)
{
	// 常駐リソース（SOUND / EFFEKSEER / FONT / MODEL）以外の読み込み済みハンドルを削除
	// MODEL は複製ハンドルのみ解放し、元モデルはキャッシュとして保持する
	for (auto it = loadedMap_.begin(); it != loadedMap_.end();)
	{
		if (!it->second)
		{
			++it;
			continue;
		}

		ResourceBase::TYPE type = it->second->GetType();
		if (type == ResourceBase::TYPE::MODEL)
		{
			if (auto* model = dynamic_cast<ResourceModel*>(it->second))
			{
				model->ReleaseDuplicates();
			}
			++it;
		}
		else if (type != ResourceBase::TYPE::SOUND
			&& type != ResourceBase::TYPE::EFFEKSEER
			&& type != ResourceBase::TYPE::FONT)
		{
			it->second->Release();
			it = loadedMap_.erase(it);
		}
		else
		{
			++it;
		}
	}
}

void ResourceManager::Release(void)
{
	// 全読み込み済みハンドルを削除した上で登録配列を解放
	for (auto& p : loadedMap_)
	{
		if (p.second)
		{
			p.second->Release();
		}
	}

	// 読み込み済みマップと登録マップを解放
	loadedMap_.clear();
	resourcesMap_.clear();
}

const ResourceBase& ResourceManager::Load(std::wstring src)
{
	// リソースをロード	
	const ResourceBase& res = _Load(src);
	if (res.GetType() == ResourceBase::TYPE::NONE)return *dummy_;

	return res;
}

int ResourceManager::LoadModelDuplicate(std::wstring src)
{
	// リソースをロード
	ResourceBase& res = _Load(src);
	auto* model = dynamic_cast<ResourceModel*>(&res);
	if (!model)return -1;

	// モデルの複製を生成
	return model->Duplicate();
}

int ResourceManager::LoadFont(std::wstring src, int size, int thickness)
{
	// リソースをロード
	ResourceBase& res = _Load(src);
	auto* font = dynamic_cast<ResourceFont*>(&res);
	if (!font)return -1;

	// フォントハンドルを生成
	return font->Load(size, thickness);
}

Json& ResourceManager::GetJson(std::wstring src)
{
	// リソースをロード
	ResourceBase& res = _Load(src);
	auto* jsonRes = dynamic_cast<ResourceJson*>(&res);
	if (!jsonRes)
	{
		assert(false && L"JSONリソースが見つかりません");
		static Json emptyJson;
		return emptyJson;
	}

	return jsonRes->GetJson();
}

bool ResourceManager::SaveJson(std::wstring src)
{
	// リソース登録チェック
	const auto& rPair = resourcesMap_.find(src);
	if (rPair == resourcesMap_.end())return false;

	// JSONリソースにキャスト
	auto* jsonRes = dynamic_cast<ResourceJson*>(rPair->second.get());
	if (!jsonRes)return false;

	// JSONデータを保存
	return jsonRes->Save();
}

bool ResourceManager::ReloadJson(std::wstring src)
{
	// リソース登録チェック
	const auto& rPair = resourcesMap_.find(src);
	if (rPair == resourcesMap_.end())return false;

	// JSONリソースにキャスト
	auto* jsonRes = dynamic_cast<ResourceJson*>(rPair->second.get());
	if (!jsonRes)return false;

	// JSONデータを再読み込み
	jsonRes->Load();
	loadedMap_.emplace(src, jsonRes);
	return true;
}

std::wstring ResourceManager::Utf8ToWide(const std::string& str)
{
	if (str.empty()) return L"";
	int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
	if (size <= 1) return L"";
	std::wstring wstr(size - 1, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &wstr[0], size);
	return wstr;
}

ResourceManager::ResourceManager(void)
	: dummy_(std::make_unique<ResourceDummy>())
{
}

ResourceBase& ResourceManager::_Load(std::wstring src)
{
	// ロード済みチェック
	const auto& lPair = loadedMap_.find(src);
	if (lPair != loadedMap_.end())
	{
		return *lPair->second;
	}

	// リソース登録チェック
	const auto& rPair = resourcesMap_.find(src);
	if (rPair == resourcesMap_.end() || !rPair->second)
	{
		assert(false && L"未登録のリソースキーです");
		return *dummy_;
	}

	// ロード処理
	rPair->second->Load();

	// 読み込み済みマップに登録
	loadedMap_.emplace(src, rPair->second.get());

	return *rPair->second;
}

std::unique_ptr<ResourceBase> ResourceManager::GetCreatorResource(ResourceBase::TYPE type, std::wstring src)
{
	// リソースタイプに応じたリソースオブジェクトを生成
	switch (type)
	{
	case ResourceBase::TYPE::IMG:
		return std::make_unique<ResourceImage>(src);
	case ResourceBase::TYPE::MODEL:
		return std::make_unique<ResourceModel>(src);
	case ResourceBase::TYPE::FONT:
		return std::make_unique<ResourceFont>(src);
	case ResourceBase::TYPE::EFFEKSEER:
		return std::make_unique<ResourceEffect>(src);
	case ResourceBase::TYPE::JSON:
		return std::make_unique<ResourceJson>(src);
	case ResourceBase::TYPE::SOUND:
		return std::make_unique<ResourceSound>(src);
	default:
		return nullptr;
	}
}