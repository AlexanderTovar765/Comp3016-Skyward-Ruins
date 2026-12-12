#version 450 core
// Flat colour with transparency (blending is enabled while the UI draws).
// Cosy pass: rectangles can have rounded corners. The distance from the pixel to the edge
// of a rounded rectangle (a signed distance function) fades the last pixel smoothly, so
// the curve is anti-aliased.

in vec4 vColor;
in vec4 vShape;
in float vRadius;
out vec4 FragColor;

void main() {
    float alpha = vColor.a;
    if (vRadius > 0.0) {
        vec2 q = abs(vShape.xy) - (vShape.zw - vec2(vRadius));
        float d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - vRadius;
        alpha *= clamp(0.5 - d, 0.0, 1.0);
    }
    FragColor = vec4(vColor.rgb, alpha);
}
