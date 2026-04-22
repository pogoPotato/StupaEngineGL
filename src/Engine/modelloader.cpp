
#include "modelloader.h"
#include "resources.h"
#include <iostream>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <fstream>
#include <vector>
#include <cstring>
#include <filesystem>

#ifdef _HAS_ASSIMP
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#endif

#include "components.h"

using namespace std;
namespace fs = std::filesystem;

// Utility - convert assimp vec types to glm
static glm::vec3 aiVecToGlm(const aiVector3D& v)  { return glm::vec3(v.x, v.y, v.z); }
static glm::vec2 aiVecToGlm2(const aiVector3D& v) { return glm::vec2(v.x, v.y); }

// Mixamo bakes absolute linux paths. we don't care. find the file.
unsigned int ModelLoader::LoadTexture(const string& rawPath, const string& directory) {
    string filename = fs::path(rawPath).filename().string();

    vector<string> candidates;

    // try the obvious location first. shocking i know.
    candidates.push_back(directory + "/" + filename);

    // check the .fbm folder because apparently maya is a thing
    try {
        for (auto& entry : fs::directory_iterator(directory)) {
            if (entry.is_directory()) {
                string dname = entry.path().filename().string();
                if (dname.size() >= 4 && dname.substr(dname.size()-4) == ".fbm")
                    candidates.push_back(entry.path().string() + "/" + filename);
            }
        }
    } catch (...) {}

    // raw path as last resort. maybe you didn't screw up the export?
    candidates.push_back(rawPath);
    candidates.push_back(directory + "/" + rawPath);

    for (const auto& path : candidates) {
        unsigned int id = LoadTextureFromFile(path.c_str());
        if (id != 0) {
            cout << "Loaded texture: " << path << endl;
            return id;
        }
    }

    cerr << "Texture not found: " << filename << endl;
    return 0;
}

// walk the scene graph. recursively. like a spider in a web of doom.
void ModelLoader::ProcessNode(aiNode* node, const aiScene* scene, Model& model, const string& directory) {
    for (unsigned int i = 0; i < node->mNumMeshes; i++)
        model.meshes.push_back(ProcessMesh(scene->mMeshes[node->mMeshes[i]], scene, directory));
    for (unsigned int i = 0; i < node->mNumChildren; i++)
        ProcessNode(node->mChildren[i], scene, model, directory);
}

// turn assimp garbage into our format. hope it doesn't explode.
MeshData ModelLoader::ProcessMesh(aiMesh* mesh, const aiScene* scene, const string& directory) {
    MeshData meshData;

    for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
        Vertex vertex;
        vertex.position = aiVecToGlm(mesh->mVertices[i]);

        vertex.normal = mesh->HasNormals()
            ? aiVecToGlm(mesh->mNormals[i])
            : glm::vec3(0.f, 1.f, 0.f);

        vertex.texCoord = mesh->HasTextureCoords(0)
            ? aiVecToGlm2(mesh->mTextureCoords[0][i])
            : glm::vec2(0.f);

        if (mesh->HasTangentsAndBitangents()) {
            vertex.tangent = aiVecToGlm(mesh->mTangents[i]);
        } else {
            glm::vec3 c1 = glm::cross(vertex.normal, glm::vec3(0.f, 0.f, 1.f));
            glm::vec3 c2 = glm::cross(vertex.normal, glm::vec3(0.f, 1.f, 0.f));
            vertex.tangent = glm::normalize(glm::length(c1) > glm::length(c2) ? c1 : c2);
        }

        meshData.vertices.push_back(vertex);
    }

    for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
        aiFace& face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; j++)
            meshData.indices.push_back(face.mIndices[j]);
    }

    meshData.vertexCount = (int)meshData.indices.size();
    int nextBoneIndex = 0;

    for (unsigned int bi = 0; bi < mesh->mNumBones; bi++)
    {
        aiBone*     bone     = mesh->mBones[bi];
        std::string boneName = bone->mName.C_Str();

        // first time seeing this bone? give it a palette index
        if (meshData.boneIndexMap.find(boneName) == meshData.boneIndexMap.end())
        {
            meshData.boneIndexMap[boneName] = nextBoneIndex;

            // store the inverse bind pose matrix. yeah you need this. trust me.
            aiMatrix4x4& m = bone->mOffsetMatrix;
            meshData.boneOffsets.push_back(glm::mat4(
                m.a1, m.b1, m.c1, m.d1,
                m.a2, m.b2, m.c2, m.d2,
                m.a3, m.b3, m.c3, m.d3,
                m.a4, m.b4, m.c4, m.d4
            ));

            nextBoneIndex++;
        }

        int boneIndex = meshData.boneIndexMap[boneName];

        // make this bone affect the vertices it cares about
        for (unsigned int wi = 0; wi < bone->mNumWeights; wi++)
        {
            int   vid    = (int)bone->mWeights[wi].mVertexId;
            float weight = bone->mWeights[wi].mWeight;

            if (vid < 0 || vid >= (int)meshData.vertices.size()) continue;
            if (weight < 0.0001f) continue;

            auto& v = meshData.vertices[vid];

            // stick it in the first empty bone slot (max 4 because gpu limits suck)
            for (int slot = 0; slot < 4; slot++)
            {
                if (v.boneWeights[slot] == 0.f)
                {
                    v.boneIDs[slot]     = boneIndex;
                    v.boneWeights[slot] = weight;
                    break;
                }
            }
        }
    }

    if (mesh->mMaterialIndex >= 0) {
        aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

        if (material->GetTextureCount(aiTextureType_DIFFUSE) > 0) {
            aiString p; material->GetTexture(aiTextureType_DIFFUSE, 0, &p);
            meshData.textureID = LoadTexture(p.C_Str(), directory);
        }
        if (material->GetTextureCount(aiTextureType_NORMALS) > 0) {
            aiString p; material->GetTexture(aiTextureType_NORMALS, 0, &p);
            meshData.normalMapID = LoadTexture(p.C_Str(), directory);
        }

        aiColor3D color;
        if (material->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
            meshData.diffuseColor = glm::vec3(color.r, color.g, color.b);
    }

    CreateMeshGL(meshData);
    return meshData;
}

// the main entry point. if this fails your whole day is ruined.
Model ModelLoader::LoadModel(const string& filepath) {
    Model model;
    model.filepath = filepath;

    string directory = filepath.substr(0, filepath.find_last_of('/'));
    if (directory == filepath) directory = filepath.substr(0, filepath.find_last_of('\\'));
    if (directory == filepath) directory = ".";

#ifdef _HAS_ASSIMP
    cout << "Loading: " << filepath << endl;

    // throw all the optimization flags at assimp. we're only grabbing geometry here anyway.
    Assimp::Importer meshImporter;
    const aiScene* meshScene = meshImporter.ReadFile(filepath,
        aiProcess_Triangulate              |
        aiProcess_GenSmoothNormals         |
        aiProcess_CalcTangentSpace         |
        aiProcess_JoinIdenticalVertices    |
        aiProcess_ImproveCacheLocality     |
        aiProcess_RemoveRedundantMaterials |
        aiProcess_FindInvalidData          |
        aiProcess_GenUVCoords              |
        aiProcess_TransformUVCoords        |
        aiProcess_OptimizeMeshes           |
        aiProcess_FlipUVs
        // NO PreTransformVertices — bakes transforms, breaks anim offsets later
        // NO OptimizeGraph        — can collapse nodes needed for transforms
    );

    if (!meshScene || !meshScene->mRootNode || meshScene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) {
        cerr << "Mesh pass died: " << meshImporter.GetErrorString() << endl;
        return model;
    }

    ProcessNode(meshScene->mRootNode, meshScene, model, directory);
    cout << "Mesh pass survived: " << model.meshes.size() << " mesh(es) uploaded" << endl;

    // no optimization. keep the bones intact or animation dies in a fire.
    if (meshScene->mNumAnimations > 0) {
        Assimp::Importer animImporter;
        const aiScene* animScene = animImporter.ReadFile(filepath,
            aiProcess_Triangulate          |
            aiProcess_LimitBoneWeights     |   // max 4 bones/vertex
            aiProcess_PopulateArmatureData     // fills mArmature on bones
            // NO JoinIdenticalVertices — bone weights use original vert indices
            // NO OptimizeMeshes        — reorders meshes, breaks bone refs
            // NO OptimizeGraph         — collapses bone hierarchy
            // NO PreTransformVertices  — destroys skeleton entirely
        );

        if (!animScene || animScene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) {
            cerr << "Anim pass flopped - renders fine but no animations" << endl;
        } else {
            cout << "Anim pass: " << animScene->mNumAnimations << " animation(s) loaded" << endl;
            // Hook your animation extractor here:
            // AnimationLoader::ExtractFromScene(animScene, registry, rootEntity);
        }
    }

#else
    cerr << "Assimp disappeared. rebuild time." << endl;
#endif

    return model;
}
// shove data into gpu memory and pray it works
void ModelLoader::CreateMeshGL(MeshData& mesh) {
    if (!mesh.IsValid()) { cerr << "This mesh is garbage" << endl; return; }

    glGenVertexArrays(1, &mesh.VAO);
    glGenBuffers(1, &mesh.VBO);
    glGenBuffers(1, &mesh.EBO);
    glBindVertexArray(mesh.VAO);

    glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);
    glBufferData(GL_ARRAY_BUFFER, mesh.vertices.size() * sizeof(Vertex),
                 mesh.vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh.indices.size() * sizeof(unsigned int),
                 mesh.indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoord));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, tangent));
    glEnableVertexAttribArray(3);

    // BoneIDs — INTEGER type — must use IPointer, NOT regular Pointer
    glVertexAttribIPointer(5, 4, GL_INT, sizeof(Vertex),
                           (void*)offsetof(Vertex, boneIDs));
    glEnableVertexAttribArray(5);

    // BoneWeights — float
    glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          (void*)offsetof(Vertex, boneWeights));
    glEnableVertexAttribArray(6);

    glBindVertexArray(0);
    cout << "GPU mesh ready: " << mesh.vertices.size() << " verts, "
         << mesh.indices.size() << " indices" << endl;
}
// delete gpu memory. try not to leak.
void ModelLoader::CleanupMesh(MeshData& mesh) {
    if (mesh.VAO)        { glDeleteVertexArrays(1, &mesh.VAO);      mesh.VAO = 0; }
    if (mesh.VBO)        { glDeleteBuffers(1, &mesh.VBO);           mesh.VBO = 0; }
    if (mesh.EBO)        { glDeleteBuffers(1, &mesh.EBO);           mesh.EBO = 0; }
    if (mesh.textureID)  { glDeleteTextures(1, &mesh.textureID);    mesh.textureID = 0; }
    if (mesh.normalMapID){ glDeleteTextures(1, &mesh.normalMapID);  mesh.normalMapID = 0; }
}

void ModelLoader::CleanupModel(Model& model) {
    for (auto& mesh : model.meshes) CleanupMesh(mesh);
    model.meshes.clear();
}