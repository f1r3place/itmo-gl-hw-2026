#version 330 core

in vec3 frag_norm;
in vec3 frag_pos;

uniform float sun_intensity;
uniform vec3 spot_direction;
uniform float spot_intensity;
uniform vec3 light_color;
uniform vec3 view_pos;

out vec4 out_col;

const vec3 to_sun = normalize(vec3(-1.0, 1.0, 1.0));
const float outer_cos = cos(radians(14.0));
const float inner_cos = cos(radians(10.5));
const vec3 frag_color = vec3(0.82, 0.76, 0.67);

vec3 phong(vec3 normal, vec3 light_dir, vec3 view_dir, vec3 color) {
        float diffuse_strength = 0.8f;
        float specular_strength = 0.3f;

        float diffuse_cosine = max(dot(normal, light_dir), 0.0);
        if (diffuse_cosine == 0.0) return vec3(0.0);
        vec3 diffuse = diffuse_strength * diffuse_cosine * frag_color * color;

        float specular_power = 32;
        vec3 reflect_dir = reflect(-light_dir, normal);
        float reflection_cosine = max(dot(view_dir, reflect_dir), 0.0);
        float specular_factor = pow(reflection_cosine, specular_power);
        vec3 specular = specular_strength * specular_factor * color;
        return diffuse + specular;
}

void main() {
        vec3 normal = normalize(frag_norm);
        vec3 view_dir = normalize(view_pos - frag_pos);
        float ambient_strength = 0.2f;
        vec3 ambient = ambient_strength * frag_color;
        vec3 sun = sun_intensity * phong(normal, to_sun, view_dir, light_color);

        float alignment = dot(-view_dir, spot_direction);
        float cone = smoothstep(outer_cos, inner_cos, alignment);
        float distance_to_light = length(view_pos - frag_pos);
        float attenuation = 1.0 / (1.0 + 0.14 * distance_to_light * distance_to_light);
        vec3 spot = spot_intensity * cone * attenuation * phong(normal, view_dir, view_dir, vec3(1.0));

        vec3 result = ambient + sun + spot;
        out_col = vec4(result, 1.0f);
}
