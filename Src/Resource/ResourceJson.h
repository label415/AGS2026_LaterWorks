#pragma once
#include "../Libs/nlohmann/json.hpp"
#include "ResourceBase.h"

// namespaceの省略
using Json = nlohmann::json;

class ResourceJson : public ResourceBase
{
public:

	// コンストラクタ
	ResourceJson(const std::wstring& path);

	// デストラクタ
	~ResourceJson(void) override = default;

	// 読み込み
	void Load(void)override;

	// 解放
	void Release(void)override;

	// 保存
	bool Save(void) const;

	// JSONデータの取得
	Json& GetJson(void) { return jsonData_; }
	const Json& GetJson(void) const { return jsonData_; }

private:

	// JSONデータ
	Json jsonData_;

};

