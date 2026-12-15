#ifdef RB_OPENGL460
#include "engine/render/render_geometry.hpp"
//
#include <glad/glad.h>

using RG = RenderGeometry;

RG::RenderGeometry() {
    constexpr GLuint VERTEX_SLOT_0 = 0;
    constexpr GLint COMPONENTS_VEC2 = 2;
    constexpr GLint BUFFER_OFFSET_START = 0;
    enum Loc : GLuint { position = 0, texcoord = 1, color = 2, local_tex = 3 };

    glCreateVertexArrays(1, &vao);
    glCreateBuffers(1, &vbo);
    glCreateBuffers(1, &ebo);

    glNamedBufferStorage(vbo, MAX_VERTICES * sizeof(Vertex), nullptr, GL_DYNAMIC_STORAGE_BIT);
    glNamedBufferStorage(ebo, MAX_INDICES * sizeof(unsigned int), nullptr, GL_DYNAMIC_STORAGE_BIT);

    glVertexArrayVertexBuffer(vao, VERTEX_SLOT_0, vbo, BUFFER_OFFSET_START, sizeof(Vertex));
    glVertexArrayElementBuffer(vao, ebo);

    glEnableVertexArrayAttrib(vao, Loc::position);
    glVertexArrayAttribFormat(vao, Loc::position, COMPONENTS_VEC2, GL_FLOAT, GL_FALSE, offsetof(Vertex, x));
    glVertexArrayAttribBinding(vao, Loc::position, VERTEX_SLOT_0);
    //
    glEnableVertexArrayAttrib(vao, Loc::texcoord);
    glVertexArrayAttribFormat(vao, Loc::texcoord, COMPONENTS_VEC2, GL_FLOAT, GL_FALSE, offsetof(Vertex, u));
    glVertexArrayAttribBinding(vao, Loc::texcoord, VERTEX_SLOT_0);
    //
    glEnableVertexArrayAttrib(vao, Loc::color);
    glVertexArrayAttribFormat(vao, Loc::color, GL_BGRA, GL_UNSIGNED_BYTE, GL_TRUE, offsetof(Vertex, color));
    glVertexArrayAttribBinding(vao, Loc::color, VERTEX_SLOT_0);
    //
    glEnableVertexArrayAttrib(vao, Loc::local_tex);
    glVertexArrayAttribFormat(vao, Loc::local_tex, COMPONENTS_VEC2, GL_FLOAT, GL_FALSE, offsetof(Vertex, tx));
    glVertexArrayAttribBinding(vao, Loc::local_tex, VERTEX_SLOT_0);

    vertexAccumulator.reserve(MAX_VERTICES);
    std::vector<unsigned int> indices;
    indices.reserve(MAX_INDICES);
    unsigned int offset = 0;
    for (size_t i = 0; i < MAX_SPRITES; ++i) {
        indices.push_back(offset + 0);
        indices.push_back(offset + 1);
        indices.push_back(offset + 2);
        indices.push_back(offset + 3);
        indices.push_back(offset + 0);
        indices.push_back(offset + 2);
        offset += 4;
    }
    glNamedBufferSubData(ebo, 0, indices.size() * sizeof(unsigned int), indices.data());
    glBindVertexArray(vao);
}

RG::~RenderGeometry() {
    glDeleteBuffers(1, &ebo);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}

void RG::flush() {
    if (vertexAccumulator.empty())
        return;
    constexpr GLintptr BUFFER_OFFSET_START = 0;
    glNamedBufferSubData(vbo, BUFFER_OFFSET_START, vertexAccumulator.size() * sizeof(Vertex), vertexAccumulator.data());
    //
    const size_t spriteCount = vertexAccumulator.size() / 4;
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(spriteCount * 6), GL_UNSIGNED_INT, nullptr);
    vertexAccumulator.clear();
}

#endif
