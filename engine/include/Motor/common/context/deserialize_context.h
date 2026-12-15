#ifndef __DESERIALIZE_CONTEXT_H__ 
#define __DESERIALIZE_CONTEXT_H__ 1

class ECSManager;
class AssetManager;

struct DeserializeContext
{
	AssetManager& assetManager;
	ECSManager& ecs;
};


#endif // !__DESERIALIZE_CONTEXT_H__ 



