#ifndef __ASSET_MANAGER_H__
#define __ASSET_MANAGER_H__ 1


#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <filesystem>

#include "Motor/common/dev/job_system.h"
#include "Motor/common/loaders/mesh_loader.h"
#include "Motor/common/dev/texture.h"



namespace fs = std::filesystem;


class AssetBase {
public:
	virtual ~AssetBase() = default;
};

class AssetManager;

template<typename T>
class Asset : public AssetBase {
public:

	using fn = std::function<std::optional<T>(std::string_view)>;

	Asset(fn function) {
		function_ = function;
	}


	fn function_;
	std::unordered_map<std::string,std::shared_future<std::shared_ptr<T>>> asset_;
};

class AssetManager {

public:

	AssetManager(JobSystem& job_system) : job_system_(job_system) {

	}

	template <typename T>
	using fn = std::function<std::optional<T>(std::string_view)>;


	template <typename T>
	void Register(fn<T> function){
		size_t hash = typeid(T).hash_code();
		auto it = assets_.find(hash);
		if (it != assets_.end()) return;
		assets_[hash] = std::make_unique<Asset<T>>(function);
	}

	template <typename T>
	std::shared_future<std::shared_ptr<T>> Get(std::string path) {

		//Look if asset is registered
		size_t hash = typeid(T).hash_code();
		auto it = assets_.find(hash);
		if (it == assets_.end()) return {};

		//Look if it already cached
		Asset<T>* asset = dynamic_cast<Asset<T>*>(it->second.get());

		if (!asset)return{};

		auto path_it = asset->asset_.find(path);
		if (path_it != asset->asset_.end()) {
			return path_it->second;
		}

		//if not create
		auto future_asset = job_system_.Submit([path,asset]() {

			auto create = asset->function_(path);
			if (!create)return std::shared_ptr<T>{};

			auto shared_asset = std::make_shared<T>(std::move(create.value()));

			return shared_asset;
		}).share();

		asset->asset_[path] = future_asset;
		
		return future_asset;
	}


	template<typename T>
	bool IsReady(const std::string& path) {
		size_t hash = typeid(T).hash_code();
		auto it = assets_.find(hash);
		if (it == assets_.end())
			return false;

		auto* asset = dynamic_cast<Asset<T>*>(it->second.get());

		if (!asset)
			return false;

		auto path_it = asset->asset_.find(path);
		if (path_it == asset->asset_.end())
			return false;

		return path_it->second.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
	}

	void LoadDirectory(std::string directory_path) {
		for (const auto& entry : fs::recursive_directory_iterator(directory_path)) {
			if (entry.is_regular_file() && (entry.path().extension() == ".obj" || entry.path().extension() == ".glb" || entry.path().extension() == ".gltf" || entry.path().extension() == ".fbx")) {
				std::string obj_path = entry.path().generic_string();
				Get<Model>(obj_path);
				paths_model.push_back(obj_path);
			}

			if (entry.is_regular_file() && (entry.path().extension() == ".png" || entry.path().extension() == ".jpg")) {
				std::string obj_path = entry.path().generic_string();
				Get<Texture>(obj_path);
				paths_tex.push_back(obj_path);
			}
		}
	}


	std::vector<std::string> GetPathsModel() {
		std::vector<std::string> result;
		for (const auto& p : paths_model) {
			if (IsReady<Model>(p)) {
				result.push_back(p);
			}
		}

		return result;
	}


	std::vector<std::string> GetPathsTextures() {
		std::vector<std::string> result;
		for (const auto& p : paths_tex) {
			if (IsReady<Texture>(p)) {
				result.push_back(p);
			}
		}
		return result;
	}


private:
	std::unordered_map<size_t, std::unique_ptr<AssetBase>> assets_;
	std::vector<std::string> paths_model;
	std::vector<std::string> paths_tex;

	JobSystem& job_system_;

};

#endif // !__ASSET_MANAGER_H__
