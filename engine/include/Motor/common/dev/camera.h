#ifndef __CAMERA_H__
#define __CAMERA_H__ 1

#include <../deps/glm/glm.hpp>
#include <../deps/glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

class Camera{
public:
    glm::vec3 position{ 0.0f, 0.0f, 5.0f };

    float yaw = -glm::half_pi<float>();
    float pitch = 0.0f;

    glm::vec3 forward;
    glm::vec3 up = glm::vec3(0, 1, 0);
    float speed = 10.0f;

    glm::vec2 last_position;
    float sensitivity = 0.003f;


    glm::mat4 GetViewMatrix() const
    {
        return glm::lookAt(
            position,
            position + forward,
            up
        );
    }

    glm::mat4 GetProjectionMatrix(float aspectRatio) const
    {
        return glm::perspective(
            glm::radians(60.0f), 
            aspectRatio,         
            0.1f,                
            1000.0f              
        );
    }

    void Update(float dt, int w, int h);

};

#endif // !__CAMERA_H__
