// #include "Water.h"
// #include <GL/glew.h>
// #include <stb_image.h>
// #include <iostream>
// #include "GLFW/glfw3.h"
// #include <glm/glm.hpp>
// #include <glm/gtc/matrix_transform.hpp>
//
// // ------------------------------------------------------------
// // НАСТРОЙКИ ГЕРСТНЕРОВСКИХ ВОЛН (<= 8 волн)
// // ------------------------------------------------------------
// static const int MAX_WAVES = 8;
//
// // всё ниже — можно менять
// static int g_numWaves = 3;
//
// static float g_amplitude[MAX_WAVES] = {
//     0.55f, 0.40f, 0.25f,
//     0,0,0,0,0
// };
//
// static float g_wavelength[MAX_WAVES] = {
//     160.0f, 90.0f, 65.0f,
//     0,0,0,0,0
// };
//
// static float g_speed[MAX_WAVES] = {
//     0.8f, 1.1f, 1.4f,
//     0,0,0,0,0
// };
//
// static glm::vec2 g_direction[MAX_WAVES] = {
//     glm::normalize(glm::vec2(1.0f, 0.3f)),
//     glm::normalize(glm::vec2(0.4f, 0.8f)),
//     glm::normalize(glm::vec2(-0.7f, 0.5f)),
//     glm::vec2(0),glm::vec2(0),glm::vec2(0),glm::vec2(0),glm::vec2(0)
// };
// // ------------------------------------------------------------
//
//
// Water::Water(float size, float height)
//     : waterSize(size),
//       waterHeight(height),
//       shader("res/shaders/water.vert", "res/shaders/water.frag")
// {
//     float s = size;
//
//     float vertices[] = {
//         -s, 0.0f, -s,  0.0f, 0.0f,
//          s, 0.0f, -s,  1.0f, 0.0f,
//         -s, 0.0f,  s,  0.0f, 1.0f,
//          s, 0.0f,  s,  1.0f, 1.0f
//     };
//
//     glGenVertexArrays(1, &VAO);
//     glGenBuffers(1, &VBO);
//     glBindVertexArray(VAO);
//
//     glBindBuffer(GL_ARRAY_BUFFER, VBO);
//     glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
//
//     // pos(3), tex(2)
//     glEnableVertexAttribArray(0);
//     glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)0);
//
//     glEnableVertexAttribArray(1);
//     glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5*sizeof(float), (void*)(3*sizeof(float)));
//
//     // ------------------------------------------------
//     // загрузка текстур
//     // ------------------------------------------------
//     auto loadTex = [](const std::string& path) -> unsigned int {
//         unsigned int id;
//         glGenTextures(1, &id);
//         glBindTexture(GL_TEXTURE_2D, id);
//
//         glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
//         glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
//         glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
//         glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
//
//         glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
//
//         int w, h, c;
//         unsigned char* data = stbi_load(path.c_str(), &w, &h, &c, 0);
//         if (!data) {
//             std::cout << "Failed to load: " << path << std::endl;
//         } else {
//             GLenum f = (c == 4 ? GL_RGBA : GL_RGB);
//             glTexImage2D(GL_TEXTURE_2D, 0, f, w, h, 0, f, GL_UNSIGNED_BYTE, data);
//             glGenerateMipmap(GL_TEXTURE_2D);
//         }
//         stbi_image_free(data);
//
//         glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
//         return id;
//     };
//
//     dudvMap   = loadTex("res/textures/water/dudv.png");
//     normalMap = loadTex("res/textures/water/normal.png");
//
//     // ------------------------------------------------
//     // Статические uniform'ы
//     // ------------------------------------------------
//     shader.use();
//     shader.setFloat("waterLevelTolerance", 0.02f);
//     shader.setVec3("sunDir",   glm::normalize(glm::vec3(-0.2f, -1.0f, -0.15f)));
//     shader.setVec3("sunColor", glm::vec3(1.0f, 0.95f, 0.8f));
// }
//
// Water::~Water() {
//     if (VAO) glDeleteVertexArrays(1,&VAO);
//     if (VBO) glDeleteBuffers(1,&VBO);
//     if (dudvMap) glDeleteTextures(1,&dudvMap);
//     if (normalMap) glDeleteTextures(1,&normalMap);
// }
//
// void Water::render(Camera &camera, const IBLPrecompute &ibl,
//                    float deltaTime, const HeightMap& terrain)
// {
//     // включаем прозрачность
//     glEnable(GL_BLEND);
//     glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
//
//     // вода НЕ пишет в depth, чтобы террейн рендерился поверх
//     glDepthMask(GL_FALSE);
//     glEnable(GL_DEPTH_TEST);
//
//     shader.use();
//
//     // базовые uniform'ы
//     shader.setFloat("time", (float)glfwGetTime());
//     shader.setFloat("waterHeight", waterHeight);
//     shader.setVec3("cameraPos", camera.Position);
//
//     float nearPlane = 0.025f;
//     float farPlane = 1500.0f;
//     float aspect = 1920.0f / 1200.0f;
//     shader.setMat4("projection",
//         glm::perspective(glm::radians(camera.Zoom), aspect, nearPlane, farPlane));
//
//     glEnable(GL_POLYGON_OFFSET_FILL);
//     glDepthFunc(GL_LESS);
//     glPolygonOffset(-1.0f, -2.0f);
//
//     shader.setMat4("view", camera.GetViewMatrix());
//     shader.setMat4("model", glm::mat4(1.0f));
//
//     // IBL карты
//     ibl.bindMaps(shader);
//
//     // текстуры
//     glActiveTexture(GL_TEXTURE3);
//     glBindTexture(GL_TEXTURE_2D, dudvMap);
//     shader.setInt("dudvMap", 3);
//
//     glActiveTexture(GL_TEXTURE4);
//     glBindTexture(GL_TEXTURE_2D, normalMap);
//     shader.setInt("normalMap", 4);
//
//     glActiveTexture(GL_TEXTURE5);
//     glBindTexture(GL_TEXTURE_2D, terrain.getHeightmapTexID());
//     shader.setInt("terrainHeightMap", 5);
//     shader.setVec2("terrainScale", terrain.getTerrainScale());
//
//     // волны
//     shader.setInt("numWaves", g_numWaves);
//     for (int i=0; i<g_numWaves; i++)
//     {
//         shader.setFloat("amplitude["  + std::to_string(i) + "]", g_amplitude[i]);
//         shader.setFloat("wavelength[" + std::to_string(i) + "]", g_wavelength[i]);
//         shader.setFloat("speed["      + std::to_string(i) + "]", g_speed[i]);
//         shader.setVec2 ("direction["  + std::to_string(i) + "]", g_direction[i]);
//     }
//
//     // рендер quad
//     glBindVertexArray(VAO);
//     glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
//     glBindVertexArray(0);
//
//     // восстанавливаем state OpenGL
//     glDepthMask(GL_TRUE);       // вода снова может писать в depth при следующем рендере
//     glDisable(GL_BLEND);
// }
