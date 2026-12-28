#ifndef __ENTITY_FACTORY_H__
#define __ENTITY_FACTORY_H__ 1

#include <memory>
#include <unordered_map>
#include <functional>
#include <string>

#include "Motor/common/manager/ecs_manager.h"


class EntityFactory {
public:



    template<typename T>
    void Register(const std::string& name) {

        create_[name] = [](ECSManager& ecs, UUID uuid) -> std::unique_ptr<EntityHandle> {

            if (uuid == " ")
                return std::make_unique<T>(ecs);

            return std::make_unique<T>(ecs, uuid);
            };
    }

    std::unique_ptr<EntityHandle> Create(const std::string& name,ECSManager& ecs) {
        auto it = create_.find(name);

        if (it == create_.end())
            return nullptr;

        return it->second(ecs, " ");
    }

    std::unique_ptr<EntityHandle> Create(const std::string& name, ECSManager& ecs, UUID uuid) {
        auto it = create_.find(name);

        if (it == create_.end())
            return nullptr;

        return it->second(ecs, uuid);
    }


    std::vector<std::string> GetNames() const {
        std::vector<std::string> names;

        for (const auto& [name, creator] : create_) {
            names.emplace_back(name);
        }

        return names;
    }

private:

    std::unordered_map< std::string,std::function<std::unique_ptr<EntityHandle>(ECSManager&, UUID)>> create_;
};
#endif // !__ENTITY_FACTORY_H__