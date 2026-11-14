#ifndef __POST_PROCESS_COMPONENT_H__ 
#define __POST_PROCESS_COMPONENT_H__ 1

#include "Motor/common/dev/program.h"
#include <nlohmann/json.hpp>


class PostProcessComponent{

public:
	void SetProgram(std::shared_ptr<Program> program) {
		program_ = program;
	}

	void UseProgram() {
		program_->UseProgram();
	}

	void Serialize(nlohmann::json& json);
	void Deserialize(const nlohmann::json& json, struct DeserializeContext& context);

private:
	std::shared_ptr<Program> program_;
};

#endif // !__POST_PROCESS_COMPONENT_H__ 
