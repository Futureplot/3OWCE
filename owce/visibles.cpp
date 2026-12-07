#include "visibles.h"
#include "engine.h"
#include "raylib.h"
#include <vector>
#include <raymath.h>
#include <unordered_map>
#include <string>
#include <iostream>
#include <cmath>

namespace {
    const char* sSkinningVertexShader = R"(
#version 330
#define MAX_BONES 128

in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
in vec4 vertexBoneIds;
in vec4 vertexBoneWeights;

uniform mat4 mvp;
uniform mat4 boneMatrices[MAX_BONES];

out vec2 fragTexCoord;
out vec4 fragColor;

void main() {
    ivec4 boneIds = ivec4(vertexBoneIds);
    vec4 position = vec4(vertexPosition, 1.0);
    vec4 skinnedPosition =
        vertexBoneWeights.x * (boneMatrices[boneIds.x] * position) +
        vertexBoneWeights.y * (boneMatrices[boneIds.y] * position) +
        vertexBoneWeights.z * (boneMatrices[boneIds.z] * position) +
        vertexBoneWeights.w * (boneMatrices[boneIds.w] * position);

    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;
    gl_Position = mvp * skinnedPosition;
}
)";

    Shader sSkinningShader{};

    struct CachedAsset {
        Model model{};
        bool hasModel = false;
        ModelAnimation* anims = nullptr;
        int animCount = 0;
    };

    std::unordered_map<std::string, CachedAsset> sCache;

    CachedAsset* GetOrLoadAsset(const char* path, bool loadModel, bool loadAnims) {
        if (!path || path[0] == '\0') return nullptr;

        std::string key(path);
        auto it = sCache.find(key);
        if (it != sCache.end()) {
            CachedAsset& existing = it->second;
            if (loadAnims && existing.anims == nullptr && existing.animCount == 0) {
                existing.anims = LoadModelAnimations(path, &existing.animCount);
            }
            return &existing;
        }

        CachedAsset entry{};
        if (loadModel) {
            Model m = LoadModel(path);
            if (m.meshCount == 0) {
                UnloadModel(m);
                return nullptr;
            }
            entry.model = m;
            entry.hasModel = true;

            if (IsShaderValid(sSkinningShader)) {
                for (int i = 0; i < entry.model.materialCount; ++i) {
                    entry.model.materials[i].shader = sSkinningShader;
                }
            }
        }

        if (loadAnims) {
            entry.anims = LoadModelAnimations(path, &entry.animCount);
        }

        auto [inserted, _] = sCache.emplace(std::move(key), entry);
        return &inserted->second;
    }

    struct VisibleItem {
        bool active = false;
        Model model{};
        bool hasModel = false;
        float modelScale = 1.0f;
        float yawRadians = 0.0f;
        Matrix baseTransform = MatrixIdentity();

        ModelAnimation* anims = nullptr;
        int animCount = 0;
        std::vector<bool> animValid;

        int animIndex = 0;
        float frame = 0.0f;
        float speed = 1.0f;
        bool loop = true;
    };

    std::vector<VisibleItem> sItems;
}

void Visibles::Init() {
    sItems.clear();
    sCache.clear();
    sItems.push_back({}); // 0 is reserved as invalid
    sSkinningShader = LoadShaderFromMemory(sSkinningVertexShader, nullptr);
    if (!IsShaderValid(sSkinningShader) ||
        sSkinningShader.locs[SHADER_LOC_BONE_MATRICES] < 0) {
        TraceLog(LOG_ERROR, "Visibles: failed to load GPU skinning shader");
    } else {
        TraceLog(LOG_INFO, "Visibles: GPU skinning shader loaded");
    }
}

void Visibles::Shutdown() {
    for (size_t i = 1; i < sItems.size(); ++i) {
        sItems[i].active = false;
        sItems[i].hasModel = false;
        sItems[i].model = {};
        sItems[i].anims = nullptr;
        sItems[i].animCount = 0;
        sItems[i].animValid.clear();
    }
    sItems.clear();

    for (auto& [path, cached] : sCache) {
        if (cached.anims != nullptr && cached.animCount > 0) {
            UnloadModelAnimations(cached.anims, cached.animCount);
            cached.anims = nullptr;
            cached.animCount = 0;
        }
        if (cached.hasModel) {
            UnloadModel(cached.model);
            cached.model = {};
            cached.hasModel = false;
        }
    }
    sCache.clear();

    if (IsShaderValid(sSkinningShader)) UnloadShader(sSkinningShader);
    sSkinningShader = {};
}

VisibleId Visibles::Create(const char* modelPath, const char* animPath, float modelScale, Vec3f rotation, bool rootMotion) {
    if (!modelPath) return INVALID_VISIBLE;

    CachedAsset* modelAsset = GetOrLoadAsset(modelPath, true, animPath == nullptr);
    if (!modelAsset || !modelAsset->hasModel) return INVALID_VISIBLE;

    VisibleItem item{};
    item.active = true;
    item.model = modelAsset->model;
    item.hasModel = true;
    item.modelScale = modelScale;
    item.baseTransform = MatrixRotateXYZ({ rotation.x, rotation.y, rotation.z });
    item.model.transform = item.baseTransform;

    if (IsShaderValid(sSkinningShader)) {
        TraceLog(LOG_INFO, "Visibles: skinning shader locations: boneIds=%d boneWeights=%d boneMatrices=%d",
            sSkinningShader.locs[SHADER_LOC_VERTEX_BONEIDS],
            sSkinningShader.locs[SHADER_LOC_VERTEX_BONEWEIGHTS],
            sSkinningShader.locs[SHADER_LOC_BONE_MATRICES]);
        for (int i = 0; i < item.model.meshCount; ++i) {
            const Mesh& mesh = item.model.meshes[i];
            TraceLog(LOG_INFO, "Visibles: mesh %d skin buffers: ids=%d weights=%d matrices=%d material=%d",
                i, mesh.boneIds != nullptr, mesh.boneWeights != nullptr, mesh.boneMatrices != nullptr,
                item.model.meshMaterial[i]);
        }
    }

    CachedAsset* animAsset = modelAsset;
    if (animPath != nullptr && animPath[0] != '\0') {
        animAsset = GetOrLoadAsset(animPath, false, true);
    }

    if (animAsset && animAsset->anims != nullptr && animAsset->animCount > 0) {
        item.anims = animAsset->anims;
        item.animCount = animAsset->animCount;
        item.animValid.resize(item.animCount, false);
        TraceLog(LOG_INFO, "Visibles: using %d cached animations from %s (model bones: %d)",
            item.animCount, (animPath ? animPath : modelPath), item.model.boneCount);

        for (int i = 0; i < item.animCount; ++i) {
            ModelAnimation& anim = item.anims[i];
            if (!rootMotion && anim.framePoses != nullptr && anim.frameCount > 0) {
                int rootBone = -1;
                for (int bone = 0; bone < item.model.boneCount; ++bone) {
                    if (item.model.bones[bone].parent < 0) {
                        rootBone = bone;
                        break;
                    }
                }

                if (rootBone >= 0 && rootBone < anim.boneCount) {
                    const Vector3 bindRoot = item.model.bindPose[rootBone].translation;
                    for (int frame = 0; frame < anim.frameCount; ++frame) {
                        const Vector3 frameRoot = anim.framePoses[frame][rootBone].translation;
                        const Vector3 rootDelta = Vector3Subtract(frameRoot, bindRoot);
                        for (int bone = 0; bone < anim.boneCount; ++bone) {
                            anim.framePoses[frame][bone].translation =
                                Vector3Subtract(anim.framePoses[frame][bone].translation, rootDelta);
                        }
                    }
                } else {
                    TraceLog(LOG_WARNING, "Visibles: could not remove root motion from animation %d '%s'", i, anim.name);
                }
            }
            const bool skeletonValid = IsModelAnimationValid(item.model, anim);
            item.animValid[i] = skeletonValid && anim.frameCount > 0;
            TraceLog(item.animValid[i] ? LOG_INFO : LOG_WARNING,
                "Visibles: animation %d '%s': frames=%d bones=%d valid=%d",
                i, anim.name, anim.frameCount, anim.boneCount, item.animValid[i] ? 1 : 0);
        }
    } else {
        TraceLog(LOG_WARNING, "Visibles: no animations loaded from %s", (animPath ? animPath : modelPath));
    }

    for (uint32_t i = 1; i < static_cast<uint32_t>(sItems.size()); ++i) {
        if (!sItems[i].active) {
            sItems[i] = item;
            return i;
        }
    }

    sItems.push_back(item);
    return static_cast<VisibleId>(sItems.size() - 1);
}

void Visibles::Destroy(VisibleId id) {
    if (id == INVALID_VISIBLE || id >= sItems.size()) return;
    VisibleItem& item = sItems[id];
    // Cache owns the Model and ModelAnimation* lifetime; only deactivate the instance slot
    item.anims = nullptr;
    item.animCount = 0;
    item.animValid.clear();
    item.model = {};
    item.hasModel = false;
    item.active = false;
}

void Visibles::SetYaw(VisibleId id, float yawRadians) {
    if (id == INVALID_VISIBLE || id >= sItems.size() || !sItems[id].active) return;
    sItems[id].yawRadians = yawRadians;
}

void Visibles::SetAnim(VisibleId id, int animIndex, float speed, bool loop) {
    if (id == INVALID_VISIBLE || id >= sItems.size() || !sItems[id].active) return;

    VisibleItem& item = sItems[id];
    if (animIndex < 0 || animIndex >= item.animCount || !item.animValid[animIndex]) {
        TraceLog(LOG_WARNING, "Visibles: animation index %d is invalid for visible %u", animIndex, id);
        return;
    }

    if (item.animIndex != animIndex) {
        item.animIndex = animIndex;
        item.frame = 0.0f;
    }
    item.speed = speed;
    item.loop = loop;
}

void Visibles::Update(float dt) {
    if (dt <= 0.0f) return;

    constexpr float ANIMATION_FPS = 30.0f;
    for (size_t i = 1; i < sItems.size(); ++i) {
        VisibleItem& item = sItems[i];
        if (!item.active || item.animIndex < 0 || item.animIndex >= item.animCount ||
            !item.animValid[item.animIndex]) {
            continue;
        }

        const int frameCount = item.anims[item.animIndex].frameCount;
        if (frameCount <= 0) continue;

        item.frame += dt * ANIMATION_FPS * item.speed;
        if (item.loop) {
            item.frame = std::fmod(item.frame, static_cast<float>(frameCount));
            if (item.frame < 0.0f) item.frame += static_cast<float>(frameCount);
        } else {
            const float lastFrame = static_cast<float>(frameCount - 1);
            if (item.frame < 0.0f) item.frame = 0.0f;
            if (item.frame > lastFrame) item.frame = lastFrame;
        }
    }
}

void Visibles::Draw(VisibleId id, float x, float y, float z, float scale) {
    if (id == INVALID_VISIBLE || id >= sItems.size()) return;

    VisibleItem& item = sItems[id];
    if (!item.active || !item.hasModel) return;

    if (item.animIndex >= 0 && item.animIndex < item.animCount && item.animValid[item.animIndex]) {
        const int frame = static_cast<int>(item.frame);
        UpdateModelAnimationBones(item.model, item.anims[item.animIndex], frame);
    }

    DrawModelEx(
        item.model,
        { x, y, z },
        { 0.0f, 1.0f, 0.0f },
        item.yawRadians * RAD2DEG,
        { item.modelScale * scale, item.modelScale * scale, item.modelScale * scale },
        WHITE);
}