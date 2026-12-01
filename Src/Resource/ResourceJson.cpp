#include <fstream>
#include "ResourceJson.h"

ResourceJson::ResourceJson(const std::wstring& path)
	: ResourceBase(TYPE::JSON, path)
{
}

void ResourceJson::Load(void)
{
	// JSON
	std::ifstream ifs(path_.c_str());

	// ファイルが開けなかった場合は処理しない
	if (!ifs) return;

	jsonData_ = Json::parse(ifs, nullptr, true, true);
}

void ResourceJson::Release(void)
{
	// JSONデータの解放
	jsonData_.clear();
}

bool ResourceJson::Save(void) const
{
	// JSON以外のリソースタイプの場合は保存しない
	if (type_ != TYPE::JSON) return false;

	// JSONデータをファイルに保存
	std::ofstream ofs(path_.c_str());
	if (!ofs) return false;

	// JSONデータを整形して保存
	ofs << jsonData_.dump(2) << std::endl;
	return true;
}
