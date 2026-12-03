#include "gfx/Model.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <limits>
#include <stdexcept>
#include <utility>

namespace sr {

Model::Model(const std::string& path) {
    Assimp::Importer importer;
    // PreTransformVertices bakes the node hierarchy into the vertices, which is
    // all we need for static props and keeps the renderer simple.
    const aiScene* scene = importer.ReadFile(path,
        aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_JoinIdenticalVertices |
        aiProcess_PreTransformVertices | aiProcess_ImproveCacheLocality);

    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || scene->mNumMeshes == 0) {
        throw std::runtime_error("Assimp failed to load " + path + ": " + importer.GetErrorString());
    }

    glm::vec3 lo(std::numeric_limits<float>::max());
    glm::vec3 hi(std::numeric_limits<float>::lowest());

    for (unsigned m = 0; m < scene->mNumMeshes; ++m) {
        const aiMesh* src = scene->mMeshes[m];
        MeshData data;
        data.vertices.reserve(src->mNumVertices);
        for (unsigned v = 0; v < src->mNumVertices; ++v) {
            Vertex vtx;
            vtx.position = {src->mVertices[v].x, src->mVertices[v].y, src->mVertices[v].z};
            vtx.normal = src->HasNormals() ? glm::vec3(src->mNormals[v].x, src->mNormals[v].y, src->mNormals[v].z)
                                           : glm::vec3(0, 1, 0);
            vtx.uv = src->HasTextureCoords(0) ? glm::vec2(src->mTextureCoords[0][v].x, src->mTextureCoords[0][v].y)
                                              : glm::vec2(0.0f);
            data.vertices.push_back(vtx);
            lo = glm::min(lo, vtx.position);
            hi = glm::max(hi, vtx.position);
        }
        for (unsigned f = 0; f < src->mNumFaces; ++f) {
            const aiFace& face = src->mFaces[f];
            for (unsigned i = 0; i < face.mNumIndices; ++i) {
                data.indices.push_back(face.mIndices[i]);
            }
        }

        Part part{Mesh(data), glm::vec3(0.8f), glm::vec3(0.0f)};
        if (const aiMaterial* mat = scene->mMaterials[src->mMaterialIndex]) {
            aiColor3D c;
            if (mat->Get(AI_MATKEY_COLOR_DIFFUSE, c) == AI_SUCCESS) {
                part.diffuse = {c.r, c.g, c.b};
            }
            if (mat->Get(AI_MATKEY_COLOR_EMISSIVE, c) == AI_SUCCESS) {
                part.emissive = {c.r, c.g, c.b};
            }
        }
        m_parts.push_back(std::move(part));
    }
    m_bounds = {lo, hi};
}

} // namespace sr
