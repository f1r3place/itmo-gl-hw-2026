#version 330 core

layout(location=0) in vec3 norm;
layout(location=1) in vec3 pos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 trs;
uniform float morph;

out vec3 frag_norm;
out vec3 frag_pos;

vec2 square(vec2 point) {
        // compensate for the ellipse shape
        vec2 v = point * vec2(1.15, 1.0);
        float radius = length(v);
        if (radius < 0.0001) return point;

        float scale = radius / max(abs(v.x), abs(v.y));
        vec2 target = v * scale * vec2(1.10, 0.76);
        return mix(point, target, morph);
}

void main() {
        vec4 p = trs * vec4(pos, 1.0);
        vec2 ground = square(p.xz);

        const float stepSize = 0.0001;
        vec2 dx = (square(p.xz + vec2(stepSize, 0.0)) - ground) / stepSize;
        vec2 dz = (square(p.xz + vec2(0.0, stepSize)) - ground) / stepSize;
        mat3 deformation = mat3(vec3(dx.x, 0.0, dx.y), vec3(0.0, 1.0, 0.0), vec3(dz.x, 0.0, dz.y));
        mat3 transform = mat3(model) * deformation * mat3(trs);
        frag_norm = normalize(transpose(inverse(transform)) * norm);

        p.xz = ground;
        frag_pos = vec3(model * p);
        mat4 mvp = projection * view * model;
        gl_Position = mvp * p;
}
