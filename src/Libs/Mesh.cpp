#include "Mesh.h"
#include <fstream>
#include <sstream>
#include <string>

Mesh::Mesh() {
    VAO = 0;
    VBO = 0;
    IBO = 0;
    indexCount = 0;
}

Mesh::~Mesh() {
    ClearMesh();
}

void Mesh::CreateMesh(GLfloat* vertices, unsigned int* indices, unsigned int numOfVertices, unsigned int numOfIndices) {
    indexCount = numOfIndices;

    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    glGenBuffers(1, &IBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(unsigned int) * numOfIndices, indices, GL_STATIC_DRAW);

    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLfloat) * numOfVertices, vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), 0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), (void*)(3 * sizeof(GLfloat)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Mesh::CreateMeshFromData(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
    indexCount = static_cast<GLsizei>(indices.size());

    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);

    glGenBuffers(1, &IBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

    // positions
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));

    // normals
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));

    // texCoords
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoord));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

bool Mesh::CreateMeshFromOBJ(const char* path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Failed to open OBJ file: " << path << std::endl;
        return false;
    }

    std::vector<glm::vec3> temp_positions;
    std::vector<glm::vec2> temp_texcoords;
    std::vector<glm::vec3> temp_normals;
    std::vector<unsigned int> vertexIndices, texIndices, normalIndices;

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string type;
        iss >> type;

        if (type == "v") {
            glm::vec3 v;
            iss >> v.x >> v.y >> v.z;
            temp_positions.push_back(v);
        }
        else if (type == "vt") {
            glm::vec2 vt;
            iss >> vt.x >> vt.y;
            // vt.y = 1.0f - vt.y; // flip for OpenGL coordinates
            temp_texcoords.push_back(vt);
        }
        else if (type == "vn") {
            glm::vec3 vn;
            iss >> vn.x >> vn.y >> vn.z;
            temp_normals.push_back(vn);
        }
        else if (type == "f") {
            std::vector<std::string> faceTokens;
            std::string vertex;
            while (iss >> vertex)
                faceTokens.push_back(vertex);

            // ✅ ถ้ามี 3 จุด (triangle)
            if (faceTokens.size() == 3) {
                for (int i = 0; i < 3; ++i) {
                    unsigned int vi, ti, ni;
                    if (sscanf(faceTokens[i].c_str(), "%d/%d/%d", &vi, &ti, &ni) == 3) {
                        vertexIndices.push_back(vi);
                        texIndices.push_back(ti);
                        normalIndices.push_back(ni);
                    }
                }
            }
            // ✅ ถ้ามี 4 จุด (quad) → แยกเป็น 2 สามเหลี่ยม
            else if (faceTokens.size() == 4) {
                unsigned int vi[4], ti[4], ni[4];
                for (int i = 0; i < 4; ++i)
                    sscanf(faceTokens[i].c_str(), "%d/%d/%d", &vi[i], &ti[i], &ni[i]);

                // triangle 1: 0,1,2
                vertexIndices.insert(vertexIndices.end(), { vi[0], vi[1], vi[2] });
                texIndices.insert(texIndices.end(), { ti[0], ti[1], ti[2] });
                normalIndices.insert(normalIndices.end(), { ni[0], ni[1], ni[2] });

                // triangle 2: 0,2,3
                vertexIndices.insert(vertexIndices.end(), { vi[0], vi[2], vi[3] });
                texIndices.insert(texIndices.end(), { ti[0], ti[2], ti[3] });
                normalIndices.insert(normalIndices.end(), { ni[0], ni[2], ni[3] });
            }
        }
    }

    // ✅ รวม vertex ทั้งหมด
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    vertices.reserve(vertexIndices.size());
    indices.reserve(vertexIndices.size());

    for (size_t i = 0; i < vertexIndices.size(); i++) {
        Vertex vert{};
        vert.position = temp_positions[vertexIndices[i] - 1];
        vert.normal   = temp_normals[normalIndices[i] - 1];
        vert.texCoord = temp_texcoords[texIndices[i] - 1];
        vertices.push_back(vert);
        indices.push_back(static_cast<unsigned int>(i));
    }

    CreateMeshFromData(vertices, indices);

    std::cout << "✅ Loaded OBJ (tri+quad) with UVs: " << path
              << " | Vertices: " << vertices.size()
              << " | UVs: " << temp_texcoords.size() << std::endl;

    return true;
}


void Mesh::RenderMesh() {
    glBindVertexArray(VAO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void Mesh::ClearMesh() {
    if (IBO != 0) {
        glDeleteBuffers(1, &IBO);
        IBO = 0;
    }
    if (VBO != 0) {
        glDeleteBuffers(1, &VBO);
        VBO = 0;
    }
    if (VAO != 0) {
        glDeleteVertexArrays(1, &VAO);
        VAO = 0;
    }
    indexCount = 0;
}
