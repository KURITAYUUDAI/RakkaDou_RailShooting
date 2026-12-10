#include "JSONManager.h"
#include <fstream>
#include <type_traits>
#include <WindowsAPI.h>
#include "ResourcePath.h"

namespace Dict
{

std::unique_ptr<JSONManager> JSONManager::instance_ = nullptr;

using Json = nlohmann::json;

Json JSONManager::SerializeValue(const Value& value)
{
	return std::visit(
		[](const auto& current) -> Json
		{
			using T = std::decay_t<decltype(current)>;
			if constexpr (std::is_same_v<T, Vector3>)
			{
				return {
					{ "x", current.x },
					{ "y", current.y },
					{ "z", current.z },
				};
			}
			else
			{
				return current;
			}
		},
		value);
}

bool JSONManager::TryDeserializeValue(
	const Json& source, Value& destination)
{
	if (source.is_number_integer())
	{
		destination = static_cast<int32_t>(source.get<int64_t>());
		return true;
	}
	if (source.is_number_float())
	{
		destination = source.get<float>();
		return true;
	}
	if (source.is_string())
	{
		destination = source.get<std::string>();
		return true;
	}
	if (source.is_object() &&
		source.contains("x") && source["x"].is_number() &&
		source.contains("y") && source["y"].is_number() &&
		source.contains("z") && source["z"].is_number())
	{
		destination = Vector3{
			source["x"].get<float>(),
			source["y"].get<float>(),
			source["z"].get<float>(),
		};
		return true;
	}
	return false;
}

JSONManager* JSONManager::GetInstance()
{
    if (instance_ == nullptr)
    {
        instance_ = std::make_unique<JSONManager>(ConstructorKey());
    }

    return instance_.get();
}

void JSONManager::Initialize()
{
    
}

void JSONManager::Finalize()
{
    instance_.reset();
}

void JSONManager::RegisterGroup(const std::string& groupName, const Group& group)
{
    //// グループを検索
   //std::map<std::string, Group>::iterator itGroup = datas_.find(groupName);

   //// 未登録チェック
   //if (itGroup != datas_.end())
   //{

   //}

    if (datas_.contains(groupName))
    {
        datas_[groupName] = group;
    }

    Group& newGroup = datas_[groupName];

   newGroup = group;

}

void JSONManager::SaveFile(const std::string& groupName)
{
    // グループを検索
    std::map<std::string, Group>::iterator itGroup = datas_.find(groupName);

    // 未登録チェック
    assert(itGroup != datas_.end());

    Json root;

    root = Json::object();

    // jsonオブジェクト登録
    root[groupName] = Json::object();

    // 各項目について
    for (auto itItem = itGroup->second.items.begin();
        itItem != itGroup->second.items.end(); ++itItem)
    {
        // 項目名を取得
        const std::string& itemName = itItem->first;
        JSONManager::Item& item = itItem->second;

		root[groupName][itemName] = SerializeValue(item.value);
    }

    // vector配列を格納
    for (auto itItemVector = itGroup->second.itemVector.begin();
        itItemVector != itGroup->second.itemVector.end(); ++itItemVector)
    {
        const std::string& listName = itItemVector->first;
        const std::vector<JSONManager::Item>& list = itItemVector->second;

        // このリスト用のJSON配列を作成
        Json jsonList = Json::array();

		for (const Item& item : list)
		{
			jsonList.push_back(SerializeValue(item.value));
		}

        // 最終的なルートに追加
        root[groupName][listName] = jsonList;
    }

    // ディレクトリが無ければ作成する
    std::filesystem::path dir(ResourcePath::MakeString(kDirectoryPath));
    if (!std::filesystem::exists(dir))
    {
        std::filesystem::create_directories(dir);
    }

    // 書き込むJSONファイルのフルパスを合成する
    std::string fullPath = ResourcePath::MakeString(kDirectoryPath + groupName + ".json");
    // 書き込み用ファイルストリーム
    std::ofstream ofs;
    // ファイルを書き込み用に開く
    ofs.open(fullPath);

    // ファイルオープン失敗？
    if (ofs.fail())
    {
        std::string message = "Fialed open data file for wite.";
        MessageBoxA(nullptr, message.c_str(), "JSONManager", 0);
        return;
    }

    // ファイルにjson文字列を書き込む(インデント幅4)
    ofs << std::setw(4) << root << std::endl;
    // ファイルを閉じる
    ofs.close();

    std::string message = std::format("{}.json saved", groupName);
    MessageBoxA(nullptr, message.c_str(), "JSONManager", 0);
}

// ファイルを読み込み、datas_ に登録する
void JSONManager::LoadFile(const std::string& groupName)
{
    std::string fullPath = ResourcePath::MakeString(kDirectoryPath + groupName + ".json");
    if (!std::filesystem::exists(fullPath)) {
        return;
    }

    std::ifstream ifs(fullPath);
    if (!ifs.is_open()) {
        return;
    }

    Json j;
    try 
    {
        ifs >> j;
    } 
    catch (const std::exception&) 
    {
        return;
    }

    if (!j.contains(groupName)) 
    {
        return;
    }

	Group group;
	for (auto it = j[groupName].begin(); it != j[groupName].end(); ++it)
	{
		const std::string itemName = it.key();
		const Json& value = it.value();

		if (value.is_array())
		{
			std::vector<Item> itemList;
			itemList.reserve(value.size());
			for (const Json& element : value)
			{
				Value parsedValue;
				if (TryDeserializeValue(element, parsedValue))
				{
					itemList.push_back(Item{ std::move(parsedValue) });
				}
			}
			group.itemVector[itemName] = std::move(itemList);
			continue;
		}

		Value parsedValue;
		if (TryDeserializeValue(value, parsedValue))
		{
			group.items[itemName] = Item{ std::move(parsedValue) };
		}
	}

    // 上書きして登録
    datas_[groupName] = std::move(group);
}

bool JSONManager::TryGetInt(const std::string& groupName, const std::string& itemName, int32_t& out) const
{
    auto itGroup = datas_.find(groupName);
    if (itGroup == datas_.end()) return false;
    auto itItem = itGroup->second.items.find(itemName);
    if (itItem == itGroup->second.items.end()) return false;

    if (std::holds_alternative<int32_t>(itItem->second.value)) 
    {
        out = std::get<int32_t>(itItem->second.value);
        return true;
    }
    
    if (std::holds_alternative<float>(itItem->second.value)) {
        out = static_cast<int32_t>(std::get<float>(itItem->second.value));
        return true;
    }
    return false;
}

bool JSONManager::TryGetFloat(const std::string& groupName, const std::string& itemName, float& out) const
{
    auto itGroup = datas_.find(groupName);
    if (itGroup == datas_.end()) return false;
    auto itItem = itGroup->second.items.find(itemName);
    if (itItem == itGroup->second.items.end()) return false;

    if (std::holds_alternative<float>(itItem->second.value)) 
    {
        out = std::get<float>(itItem->second.value);
        return true;
    }

    if (std::holds_alternative<int32_t>(itItem->second.value)) 
    {
        out = static_cast<float>(std::get<int32_t>(itItem->second.value));
        return true;
    }
    return false;
}

bool JSONManager::TryGetVector3(const std::string& groupName, const std::string& itemName, Vector3& out) const
{
    auto itGroup = datas_.find(groupName);
    if (itGroup == datas_.end()) return false;
    auto itItem = itGroup->second.items.find(itemName);
    if (itItem == itGroup->second.items.end()) return false;

    if (std::holds_alternative<Vector3>(itItem->second.value)) 
    {
        out = std::get<Vector3>(itItem->second.value);
        return true;
    }
    return false;
}

bool JSONManager::TryGetString(const std::string& groupName, const std::string& itemName, std::string& out) const
{
    auto itGroup = datas_.find(groupName);
    if (itGroup == datas_.end()) return false;
    auto itItem = itGroup->second.items.find(itemName);
    if (itItem == itGroup->second.items.end()) return false;

    if (std::holds_alternative<std::string>(itItem->second.value))
    {
        out = std::get<std::string>(itItem->second.value);
        return true;
    }

    return false;
}

} // namespace Dict
