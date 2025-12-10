#pragma once
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "../tools/Shader.h"
#include "../../graphics/Model/Model.h"
#include "../Heightmap/Heightmap.h"

struct TreeInstance {
    glm::vec3 position;
    float rotation;
    float scale;
};

class TreeInstancing {
public:
    TreeInstancing(Model* treeModel, HeightMap* terrain);
    ~TreeInstancing();

    void generateTrees(int count, int seed);
    void render(const glm::mat4& projection, const glm::mat4& view, Shader& shader);

private:
    Model* model;
    HeightMap* terrain;
    std::vector<TreeInstance> trees;

    unsigned int instanceVBO;
    std::vector<glm::mat4> modelMatrices;

    void updateInstanceBuffer();
    bool isValidTreePosition(const glm::vec3& pos);
};