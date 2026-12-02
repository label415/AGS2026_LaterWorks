#pragma once
#include <map>
#include <memory>
#include <string>
#include "../../Resource/ResourceBase.h"
#include "../../Resource/ResourceJson.h"
#include "../../Template/Singleton.h"

class ResourceManager : public Singleton<ResourceManager>
{
	friend class Singleton<ResourceManager>;
public:

	// 初期化
	void Init(void);

	// 解放(シーン切替時に常駐リソース以外を一旦解放)
	void Reset(void);

	// リソースの完全解放
	void Release(void);

	// リソースのロード
	const ResourceBase& Load(std::wstring src);

	// リソースの複製ロード
	int LoadModelDuplicate(std::wstring src);

	// フォントのロード
	int LoadFont(std::wstring src, int size, int thickness);

	// JSONデータの取得
	Json& GetJson(std::wstring src);

	// JSONデータのファイル保存
	bool SaveJson(std::wstring src);

	// JSONデータのファイル再読み込み
	bool ReloadJson(std::wstring src);

	// UTF-8 の std::string を std::wstring に変換する
	std::wstring Utf8ToWide(const std::string& str);

private:

	// リソース管理の対象
	std::map<std::wstring, std::unique_ptr<ResourceBase>> resourcesMap_;

	// 読み込み済みリソース
	std::map<std::wstring, ResourceBase*> loadedMap_;

	// ダミーリソース
	std::unique_ptr<ResourceBase> dummy_;

	// デフォルトコンストラクタをprivateにして、
	// 外部から生成できない様にする
	ResourceManager(void);

	// コピーコンストラクタ
	ResourceManager(const ResourceManager& manager) = delete;

	// デストラクタ
	~ResourceManager(void) override = default;

	// 内部ロード
	ResourceBase& _Load(std::wstring src);

	// リソースタイプに応じた生成
	std::unique_ptr<ResourceBase> GetCreatorResource(ResourceBase::TYPE type, std::wstring src);
};