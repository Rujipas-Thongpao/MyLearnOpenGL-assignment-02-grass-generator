#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#define STB_IMAGE_IMPLEMENTATION
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "stb_image.h"
#include "Shader.h"
#include "Camera.h"
#include "Time.h"
#include <iostream>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);

// settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 800;

Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
Time myTime;

int main()
{
	// glfw: initialize and configure
	// ------------------------------
	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

	// glfw window creation
	// --------------------
	GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", NULL, NULL);
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
	glfwSetCursorPosCallback(window, mouse_callback);
	glfwSetScrollCallback(window, scroll_callback);

	// glad: load all OpenGL function pointers
	// ---------------------------------------
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		std::cout << "Failed to initialize GLAD" << std::endl;
		return -1;
	}

	// build and compile our shader program
	// ------------------------------------
	Shader ourShader("vertex.vs", "fragment.fs"); // you can name your shader files however you like
	Shader lightShader("lightVertex.vs", "lightFragment.fs");


	// setup transform matrices
	const int numGrassBlades = 100000;
	glm::vec2 translations[numGrassBlades];
	int index = 0;
	float offset = 0.1f;
	int w = std::sqrt(numGrassBlades);
	for (int y = -w; y < w; y += 2)
	{
		for (int x = -w; x < w; x += 2)
		{
			glm::vec2 translation;
			translation.x = (float)x / 20.0f + offset;
			translation.y = (float)y / 20.0f + offset;
			translations[index++] = translation;
			if (index >= numGrassBlades) break;
		}
		if (index >= numGrassBlades) break;
	}
	// fill remaining if any
	for (; index < numGrassBlades; ++index) translations[index] = glm::vec2(0.0f);

	// store instance data in an array buffer
	// --------------------------------------
	unsigned int instanceVBO;
	glGenBuffers(1, &instanceVBO);
	glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(glm::vec2) * numGrassBlades, &translations[0], GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);


	// set up vertex data (and buffer(s)) and configure vertex attributes
	// ------------------------------------------------------------------

	float grassBladeVertices[] = {
		// positions          // normals           // UVs
		// Base vertices (bottom of blade)
		-0.05f,  0.0f,  0.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.0f,  // left base
		 0.05f,  0.0f,  0.0f,  0.0f, 0.0f, 1.0f,  1.0f, 0.0f,  // right base

		 // Lower-middle vertices
		 -0.04f,  0.3f,  0.0f,  0.0f, 0.1f, 1.0f,  0.1f, 0.3f,  // left lower-mid
		  0.04f,  0.3f,  0.0f,  0.0f, 0.1f, 1.0f,  0.9f, 0.3f,  // right lower-mid

		  // Middle vertices (blade starts to narrow and curve)
		  -0.03f,  0.6f,  0.05f, 0.0f, 0.3f, 0.95f, 0.2f, 0.6f,  // left mid
		   0.03f,  0.6f,  0.05f, 0.0f, 0.3f, 0.95f, 0.8f, 0.6f,  // right mid

		   // Upper vertices (narrower)
		   -0.015f, 0.85f, 0.1f,  0.0f, 0.5f, 0.87f, 0.3f, 0.85f, // left upper
			0.015f, 0.85f, 0.1f,  0.0f, 0.5f, 0.87f, 0.7f, 0.85f, // right upper

			// Tip vertex (single point)
			 0.0f,   1.0f,  0.15f, 0.0f, 0.7f, 0.71f, 0.5f, 1.0f   // tip
	};

	// Triangle strip indices for efficient rendering
	unsigned int grassBladeIndices[] = {
		0, 1, 2, 3, 4, 5, 6, 7, 8
	};

	unsigned int VBO, VAO;
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);

	// Bind VAO first then set vertex attributes (including instance attribute) while VAO is bound.
	glBindVertexArray(VAO);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(grassBladeVertices), grassBladeVertices, GL_STATIC_DRAW);

	// position attribute
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	// normal attribute
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	// texture coord attribute
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
	glEnableVertexAttribArray(2);

	// instance attribute must be set while VAO is bound so it's part of the VAO state
	glEnableVertexAttribArray(3);
	glBindBuffer(GL_ARRAY_BUFFER, instanceVBO); // this attribute comes from a different vertex buffer
	glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glVertexAttribDivisor(3, 1); // tell OpenGL this is an instanced vertex attribute.

	// unbind VAO
	glBindVertexArray(0);

	// Initialize ImGUI
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	ImGui::StyleColorsDark();
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 330");

	// runtime noise parameters (exposed via ImGui)
	float noiseSpeed = 1.0f;
	float noiseAmplitude = 0.15f;
	float noiseScale = 1.0f;

	float skyColor[3] = { 69.0f/256.0f, 133.0f/256.0f, 133.0f/256.0f };
	float grassColor[3] = { 0.0f, 1.0f, 0.0f };
	float grassTipColor[3] = { 242.0f/256.0f, 1.0f, 133.0f/256.0f };

	// render loop
	// -----------
	while (!glfwWindowShouldClose(window))
	{
		// input
		// -----
		myTime.DeltaTime();
		processInput(window);

		// start new ImGui frame
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();

		// small ImGui panel to change noise parameters
		ImGui::Begin("Noise Controls");
		ImGui::SliderFloat("Speed", &noiseSpeed, 0.0f, 10.0f);
		ImGui::SliderFloat("Amplitude", &noiseAmplitude, 0.0f, 1.0f);
		ImGui::SliderFloat("Scale", &noiseScale, 0.0f, 10.0f);
		ImGui::Text("Instances: %d", numGrassBlades);
		ImGui::ColorEdit3("Sky Color", skyColor);
		ImGui::ColorEdit3("Grass Color", grassColor);
		ImGui::ColorEdit3("Grass Tip Color", grassTipColor);
		ImGui::End();

		// render
		// ------
		glEnable(GL_DEPTH_TEST);

		glClearColor(skyColor[0], skyColor[1], skyColor[2], 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glm::mat4 view = glm::mat4(1.0f);
		view = camera.GetViewMatrix();

		// note that we're translating the scene in the reverse direction of where we want to move
		glm::mat4 projection;
		projection = glm::perspective(camera.Zoom, 800.0f / 800.0f, 0.1f, 100.0f);

		// Draw Light Source
		glm::vec3 lightPosition = glm::vec3(0.0f, 2.0f, 0.0f);

		// Draw Mesh;
		ourShader.use();
		ourShader.setMat4("view", view);
		ourShader.setMat4("projection", projection);

		// IMPORTANT: set model (vertex shader expects it). use identity (positions + instance offset handled in VS)
		glm::mat4 model = glm::mat4(1.0f);
		ourShader.setMat4("model", model);

		// pass animated time + noise params
		float t = static_cast<float>(glfwGetTime());
		ourShader.setFloat("uTime", t);
		ourShader.setFloat("noiseSpeed", noiseSpeed);
		ourShader.setFloat("noiseAmplitude", noiseAmplitude);
		ourShader.setFloat("noiseScale", noiseScale);

		ourShader.setVec3("lightPosition", lightPosition.x, lightPosition.y, lightPosition.z);

		ourShader.setVec3("ViewDirWS", camera.Position[0], camera.Position[1], camera
		.Position[2]);
		ourShader.setVec3("lightColor", 1.0f, 1.0f,1.0f);

		ourShader.setVec3("material.ambient", skyColor[0], skyColor[1],skyColor[2]);
		ourShader.setVec3("material.diffuse", grassColor[0], grassColor[1], grassColor[2]);
		ourShader.setVec3("grassTipColor", grassTipColor[0], grassTipColor[1], grassTipColor[2]);
		ourShader.setVec3("material.specular", 0.5f, 0.5f, 0.5f);
		ourShader.setFloat("material.shininess", 1.0f);

		glBindVertexArray(VAO);
		glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 9, numGrassBlades);
		glBindVertexArray(0);

		// render ImGui
		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

		// glfw: swap buffers and poll IO events (keys pressed/released, mouse moved etc.)
		// -------------------------------------------------------------------------------
		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	// optional: de-allocate all resources once they've outlived their purpose:
	// ------------------------------------------------------------------------
	glDeleteVertexArrays(1, &VAO);
	glDeleteBuffers(1, &VBO);
	glDeleteBuffers(1, &instanceVBO);

	// ImGui cleanup
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	// glfw: terminate, clearing all previously allocated GLFW resources.
	// ------------------------------------------------------------------
	glfwTerminate();
	return 0;
}

// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
// ---------------------------------------------------------------------------------------------------------
void processInput(GLFWwindow* window)
{
	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		camera.ProcessKeyboard(FORWARD, myTime.deltaTime);
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
		camera.ProcessKeyboard(LEFT, myTime.deltaTime);
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
		camera.ProcessKeyboard(BACKWARD, myTime.deltaTime);
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
		camera.ProcessKeyboard(RIGHT, myTime.deltaTime);
	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		glfwSetWindowShouldClose(window, true);

}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes
// ---------------------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	// make sure the viewport matches the new window dimensions; note that width and 
	// height will be significantly larger than specified on retina displays.
	glViewport(0, 0, width, height);
}

float lastX = SCR_WIDTH / 2.0f, lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;
void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
	if (firstMouse)
	{
		lastX = xpos;
		lastY = ypos;
		firstMouse = false;
	}

	float xoffset = xpos - lastX;
	float yoffset = lastY - ypos; // reversed since y-coordinates range from bottom to top
	lastX = xpos;
	lastY = ypos;
	camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
	// camera.ProcessMouseScroll(yoffset);
}
