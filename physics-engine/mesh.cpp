#include"mesh.h"
#include"Material.h"

Mesh::Mesh(std::vector<Vertex>& vertices, std::vector<GLuint>& indices) {
	Mesh::vertices = vertices;
	Mesh::indices = indices;

	VAO.Bind();

	//refrencing vertices to VBO EBO
	VBO VBO(vertices);
	EBO EBO(indices);
	VAO.LinkAttrib(VBO, 0, 3, GL_FLOAT, sizeof(Vertex), (void*)0);
	VAO.LinkAttrib(VBO, 1, 3, GL_FLOAT, sizeof(Vertex), (void*)(3 * sizeof(float)));
	VAO.LinkAttrib(VBO, 2, 3, GL_FLOAT, sizeof(Vertex), (void*)(6 * sizeof(float)));
	VAO.LinkAttrib(VBO, 3, 2, GL_FLOAT, sizeof(Vertex), (void*)(9 * sizeof(float)));
	VAO.Unbind();
	VBO.Unbind();
}

void Mesh::Draw(Shader& shader,
	Camera& camera,
	glm::mat4 matrix,
	glm::vec3 translation,
	glm::quat rotation,
	glm::vec3 scale,
	Material& material
	)
{
	shader.Activate();
	VAO.Bind();


	//diffuse texture
	if (material.diffuseTexture != nullptr) {
		glUniform1i(glGetUniformLocation(shader.ID, "hasDiffuseTexture"), 1);

		material.diffuseTexture->texunit(shader, "diffuse0", 0);
		material.diffuseTexture->Bind();
	}
	else {
		glUniform1i(glGetUniformLocation(shader.ID, "hasDiffuseTexture"),0);

	}

	//specular texture

	if (material.specularTexture != nullptr) {
		glUniform1i(glGetUniformLocation(shader.ID, "hasSpecularTexture"), 1);

		// Bind specular map to texture unit 1 so it does not overwrite diffuse0 on unit 0.
		material.specularTexture->texunit(shader, "specular0", 1);
		material.specularTexture->Bind();
	}
	else
	{
		glUniform1i(glGetUniformLocation(shader.ID, "hasSpecularTexture"), 0);
	}

	glUniform3f(glGetUniformLocation(shader.ID, "materialDiffuseColor"),
		material.diffusecolor.x,
		material.diffusecolor.y,
		material.diffusecolor.z);

	glUniform3f(glGetUniformLocation(shader.ID, "materialSpecularColor"),
		material.specularColor.x,
		material.specularColor.y,
		material.specularColor.z);

	glUniform1f(glGetUniformLocation(shader.ID, "materialShininess"), material.shininess);
	// GLSL `bool` uniforms must be uploaded with glUniform1i (glUniform1f triggers GL_INVALID_OPERATION).
	glUniform1i(glGetUniformLocation(shader.ID, "materialEmissive"), material.emissive ? 1 : 0);
	glUniform1f(glGetUniformLocation(shader.ID, "materialEmissionStrength"), material.emissionStrength);
	glUniform3f(glGetUniformLocation(shader.ID, "materialAtmosphereColor"),
		material.atmosphereColor.x,
		material.atmosphereColor.y,
		material.atmosphereColor.z);
	glUniform1f(glGetUniformLocation(shader.ID, "materialAtmosphereStrength"), material.atmosphereStrength);

	glUniform3f(glGetUniformLocation(shader.ID, "camPos"), camera.Position.x, camera.Position.y, camera.Position.z);
	camera.Matrix(shader, "camMatrix");

	glm::mat4 trans = glm::mat4(1.0f);
	glm::mat4 rot = glm::mat4(1.0f);
	glm::mat4 sca = glm::mat4(1.0f);

	trans = glm::translate(trans, translation);
	rot = glm::mat4_cast(rotation);
	sca = glm::scale(sca, scale);

	glUniformMatrix4fv(glGetUniformLocation(shader.ID, "translation"), 1, GL_FALSE, glm::value_ptr(trans));
	glUniformMatrix4fv(glGetUniformLocation(shader.ID, "rotation"), 1, GL_FALSE, glm::value_ptr(rot));
	glUniformMatrix4fv(glGetUniformLocation(shader.ID, "scale"), 1, GL_FALSE, glm::value_ptr(sca));
	glUniformMatrix4fv(glGetUniformLocation(shader.ID, "model"), 1, GL_FALSE, glm::value_ptr(matrix));

	glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);


}