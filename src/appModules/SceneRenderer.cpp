
#include "SceneRenderer.hpp"

#include <iostream>
#include <glm/gtc/type_ptr.hpp>
#include "../scene/draw/Sphere.hpp"
#include "../scene/draw/Cube.hpp"
#include "../repositories/ResourceRepository.hpp"
#include <GLFW/glfw3.h>

#include "../scene/draw/Rectangle.hpp"
#include "../resources/Utility.hpp"
#include "../../includes/stb_image.h"
#include "../repositories/SceneRepository.hpp"

#define CUBE_WIDTH 5


void SceneRenderer::free() {
    glDeleteBuffers(1, &matricesUBO);
    glDeleteBuffers(1, &positionsSSBO);
    glDeleteBuffers(1, &displacementMatrixSSBO);
    Sphere::free();
    ResourceRepository::clear();
    Rectangle::free();
    Cube::free();
}

void SceneRenderer::init(glm::ivec2 windowSize) {
    loadShaders();
    initUniformBlocks();
    initSSBOBlocks();
    loadTextures();
    initializeFramebuffers(windowSize);
    initializeScene();
}

void SceneRenderer::initializeFramebuffers(glm::ivec2 windowSize) {
    using RM = ResourceRepository;
    RM::addTexture("depthMap", Texture::createTexture(windowSize, GL_DEPTH_COMPONENT, GL_DEPTH_COMPONENT, GL_FLOAT));
    Texture depthMap = RM::getTexture("depthMap");
    glBindTexture(GL_TEXTURE_2D, depthMap.getID());
    Texture::setParameters(GL_TEXTURE_2D, GL_REPEAT, GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, 0);

    glGenFramebuffers(1, &depthFBO.ID);
    glBindFramebuffer(GL_FRAMEBUFFER, depthFBO.ID);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap.getID(), 0);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);

        if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            std::cout << "ERROR::FRAMEBUFFER:: Framebuffer is not complete!\n";
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    RM::getShader("waterSurfaceShader").use();
    Utility::createFrameBuffer(solidObjectsFBO, windowSize, false,1);
    Texture::bind(solidObjectsFBO.buffers[0], GL_TEXTURE_2D, RM::getShader("waterSurfaceShader"), "solidObjectsTexture", 6);
}


void SceneRenderer::initSSBOBlocks() {
    std::vector<glm::vec4> positions{};
    initPositions(positions);

    glGenBuffers(1, &positionsSSBO);
    const GLuint posBufferSize = positions.size() * sizeof(glm::vec4);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, positionsSSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, posBufferSize, positions.data(), GL_STATIC_DRAW);

    glGenBuffers(1, &displacementMatrixSSBO);
    const GLuint disBufferSize = positions.size() * sizeof(glm::mat4);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, displacementMatrixSSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, disBufferSize, nullptr, GL_DYNAMIC_DRAW);
}

void SceneRenderer::initPositions(std::vector<glm::vec4> & positions) {
    const int offset = 10;
    for (unsigned int i = 0; i < CUBE_WIDTH; i++) {
        for (unsigned int j = 0; j < CUBE_WIDTH; j++) {
            positions.emplace_back(i * offset, 0, j * offset, 0);
        }
    }
}

void SceneRenderer::loadTextures() {
    using RM =  ResourceRepository;

    RM::addTexture("lakeSkybox", Texture::cubemapFromDirectory("../resources/textures/cubemaps/lake/"));
    stbi_set_flip_vertically_on_load(true);
    RM::addTexture("lakeIrradianceMap", Texture::cubemapFromDirectory("../resources/textures/cubemaps/lake_IrradianceMap/"));
    RM::addTexture("brdfLUT", Texture::textureFromFile("brdfLUT.png", "../resources/textures"));
    stbi_set_flip_vertically_on_load(false);
    RM::addTexture("deepBlue", Texture::createColorTexture(glm::vec3(0.0f, 0.05f, 0.1f)));
    RM::addTexture("white", Texture::createColorTexture(glm::vec3(1.0f)));
    RM::addTexture("red", Texture::createColorTexture(glm::vec3(1.0f, 0.0f, 0.0f)));
    RM::addTexture("noiseNormalMap", Texture::textureFromFile("noiseNormals5.png", "../resources/textures", GL_REPEAT));

    createIBLTextures();
}


void SceneRenderer::loadShaders() {
    using RM = ResourceRepository;
    RM::addShader("waterSurfaceShader", Shader::createShader("waterSurface.vert",
        "waterSurface.frag", nullptr, "waterSurface.tesc", "waterSurface.tese"));
    RM::addShader("monoColorShader", Shader::createShader("monoColor.vert", "monoColor.frag"));
    RM::addShader("skyboxShader", Shader::createShader("cubemap.vert", "cubemap.frag"));
    RM::addShader("object", Shader::createShader("object.vert", "pbr.frag"));
    RM::addShader("displacement", Shader::createComputeShader("displacement.comp"));
    RM::addShader("depthShader", Shader::createShader("depth.vert", "depth.frag"));
}

void SceneRenderer::initUniformBlocks() {
    using RM = ResourceRepository;
    glGenBuffers(1, &matricesUBO);
    glBindBuffer(GL_UNIFORM_BUFFER, matricesUBO);
    glBufferData(GL_UNIFORM_BUFFER, 2*sizeof(glm::mat4), nullptr, GL_STATIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    glBindBufferRange(GL_UNIFORM_BUFFER, 0, matricesUBO, 0, 2*sizeof(glm::mat4));

    RM::getShader("monoColorShader").setUniformBlock("Matrices", 0);
    RM::getShader("waterSurfaceShader").setUniformBlock("Matrices", 0);
    RM::getShader("skyboxShader").setUniformBlock("Matrices", 0);
    RM::getShader("object").setUniformBlock("Matrices", 0);
    RM::getShader("depthShader").setUniformBlock("Matrices", 0);

}

void SceneRenderer::initializeScene() {
    using RM = ResourceRepository;

    Shader waterSurfaceShader = RM::getShader("waterSurfaceShader");
    waterSurfaceShader.use();
    RM::getTexture("lakeIrradianceMap").bind(waterSurfaceShader, "environment.irradianceMap",1);
    RM::getTexture("prefilterMap").bind(waterSurfaceShader, "environment.prefilterMap",2);
    RM::getTexture("brdfLUT").bind(waterSurfaceShader, "environment.brdfLUT",3);
    RM::getTexture("noiseNormalMap").bind(waterSurfaceShader, "noiseNormalMap",4);
    RM::getTexture("depthMap").bind(waterSurfaceShader, "depthMap", 5);

    Shader objectShader = RM::getShader("object");
    objectShader.use();
    RM::getTexture("lakeIrradianceMap").bind(objectShader, "environment.irradianceMap",1);
    RM::getTexture("prefilterMap").bind(objectShader, "environment.prefilterMap",2);
    RM::getTexture("brdfLUT").bind(objectShader, "environment.brdfLUT",3);
}

void SceneRenderer::createIBLTextures() {
    Utility::FrameBuffer envCubemapFBO;
    Utility::createFrameBuffer(envCubemapFBO, glm::ivec2(512), true, 0);

    glm::mat4 captureProjection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 10.0f);
    glm::mat4 captureView[] = {
        glm::lookAt(glm::vec3(0.0f), glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(-1.0f, 0.0f, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(0.0f, -1.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(0.0f, -1.0f, 0.0f)),
        glm::lookAt(glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, -1.0f, 0.0f))
    };

    glBindFramebuffer(GL_FRAMEBUFFER, envCubemapFBO.ID);
        glBindRenderbuffer(GL_RENDERBUFFER, envCubemapFBO.renderBuffer);
        createPrefilteredMipMaps(captureProjection, &captureView[0]);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glDeleteFramebuffers(1, &envCubemapFBO.ID);
    glDeleteRenderbuffers(1, &envCubemapFBO.renderBuffer);
}

void SceneRenderer::createPrefilteredMipMaps(const glm::mat4 & captureProjection, const glm::mat4 * captureView) {
    constexpr glm::ivec2 MIPMAPS_SIZE(512);
    Texture prefilterMap = Texture::createCubemapTexture(MIPMAPS_SIZE);
    ResourceRepository::addTexture("prefilterMap", prefilterMap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, prefilterMap.getID());
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_CUBE_MAP);

    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    Shader prefilterConvolutionShader = Shader::createShader("pbr/position.vert", "pbr/prefilterConvolution.frag");
    prefilterConvolutionShader.use();
    prefilterConvolutionShader.setMat4("projection", captureProjection);
    ResourceRepository::getTexture("lakeSkybox").bind(prefilterConvolutionShader, "environmentMap", 0);

    uint maxMipLevels = 5;
    for (uint mipLevel = 0; mipLevel < maxMipLevels; mipLevel++) {
        glm::ivec2 resolution =  glm::ivec2(static_cast<float>(MIPMAPS_SIZE.x) * std::pow(0.5, mipLevel));
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, resolution.x, resolution.y);
        glViewport(0, 0, resolution.x, resolution.y);
        float roughness = (float) mipLevel / (float)(maxMipLevels-1);
        prefilterConvolutionShader.setFloat("roughness", roughness);
        for (uint i = 0; i < 6; i++) {
            prefilterConvolutionShader.setMat4("view", captureView[i]);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, prefilterMap.getID(), mipLevel);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            Cube::draw();
        }
    }
    glDeleteProgram(prefilterConvolutionShader.getID());
}

void SceneRenderer::draw(const float currentFrame, const Camera & camera, const glm::ivec2 windowSize) const {
    using RM = ResourceRepository;
    using SR = SceneRepository;

    glBindBuffer(GL_UNIFORM_BUFFER, matricesUBO);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(glm::mat4), glm::value_ptr(camera.getProjectionMatrix(windowSize)));
    glBufferSubData(GL_UNIFORM_BUFFER, sizeof(glm::mat4), sizeof(glm::mat4), glm::value_ptr(camera.getViewMatrix()));
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    glViewport(0, 0, windowSize.x, windowSize.y);
    glPatchParameteri(GL_PATCH_VERTICES, 4);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    //glPolygonMode( GL_FRONT_AND_BACK, GL_LINE );

    computePositions(currentFrame);

    renderDepthMap(windowSize);

    //FINAL PASS

    glBindFramebuffer(GL_FRAMEBUFFER, solidObjectsFBO.ID); //todo depth map rendering and this pass could use the same frambuffer, with one draw call ?
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        Shader objectShader = RM::getShader("object");
        objectShader.use();
        objectShader.setVec3("viewPos", camera.getPosition());
        drawObjects(objectShader);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawObjects(objectShader);

    Shader waterSurfaceShader = RM::getShader("waterSurfaceShader");
    waterSurfaceShader.use();
    waterSurfaceShader.setFloat("time", currentFrame);
    waterSurfaceShader.setVec3("viewPos", camera.getPosition());
    SR::getWaterSurface()->draw(waterSurfaceShader);


    Shader skyboxShader = RM::getShader("skyboxShader");
    Cube::drawSkyBox(skyboxShader, RM::getTexture("lakeSkybox"), "skybox");
}

void SceneRenderer::drawObjects(const Shader & shader) const {
    Cube cube;
    cube.material.texture_diffuse0 = ResourceRepository::getTexture("red");
    for (int i = 0; i < CUBE_WIDTH*CUBE_WIDTH; i++) {
        shader.setInt("modelIndex", i);
        cube.draw(shader);
    }
}

void SceneRenderer::drawWorldCursor(const glm::vec3 worldCursorPos) const {
    glDisable(GL_DEPTH_TEST);
    Shader monoColorShader = ResourceRepository::getShader("monoColorShader");
    monoColorShader.use();
    monoColorShader.setVec4("color", glm::vec4(0.0, 0.5, 1.0, 0.5));

    Sphere worldCursor;
    worldCursor.position = worldCursorPos + glm::vec3(0.0, 0.0, 0.0);
    worldCursor.draw(monoColorShader);
}

void SceneRenderer::computePositions(float currentFrame) const {
    Shader positionsComputer = ResourceRepository::getShader("displacement");
    positionsComputer.use();

    std::shared_ptr<WaterSurface> water = SceneRepository::getWaterSurface();
    water->setUniforms(positionsComputer);
    positionsComputer.setFloat("time", currentFrame);

    glDispatchCompute(CUBE_WIDTH, CUBE_WIDTH, 1);

    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

void SceneRenderer::renderDepthMap(glm::ivec2 windowSize) const {
    Shader depthShader = ResourceRepository::getShader("depthShader");
    glBindFramebuffer(GL_FRAMEBUFFER, depthFBO.ID);
        glViewport(0, 0, windowSize.x, windowSize.y);
        glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        depthShader.use();
        drawObjects(depthShader);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

