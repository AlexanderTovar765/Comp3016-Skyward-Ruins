#version 450 core
// Full-screen triangle generated from gl_VertexID (no vertex buffer needed).

out vec2 vNdc;

void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2) * 2.0 - 1.0; // (-1,-1) (3,-1) (-1,3)
    vNdc = p;
    gl_Position = vec4(p, 1.0, 1.0);
}
