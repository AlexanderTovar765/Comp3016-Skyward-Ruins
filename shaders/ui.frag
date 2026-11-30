#version 450 core
// Flat colour with transparency (blending is enabled while the UI draws).

in vec4 vColor;
out vec4 FragColor;

void main() {
    FragColor = vColor;
}
