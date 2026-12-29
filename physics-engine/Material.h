#ifndef MATERIAL_CLASS_H
#define MATERIAL_CLASS_H

#include<glm/glm.hpp>
#include<vector>

#include"Texture.h"

class Material {
	public:
		glm::vec3 diffusecolor;
		glm::vec3 specularColor;

		float shininess;

		Texture* diffuseTexture = nullptr;
		Texture* specularTexture = nullptr;

		bool  emissive = false;
		float emissionStrength = 1.0f;

		// Optional Fresnel rim glow for planets with atmospheres (linear/sRGB color tint + intensity).
		glm::vec3 atmosphereColor = glm::vec3(0.0f);
		float atmosphereStrength = 0.0f;

		Material();
};



#endif // !MATERIAL_CLASS_H

