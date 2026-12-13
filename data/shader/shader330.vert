#version 330 core

in vec2 texcoord;
in vec3 position;
in vec4 diffuse;

out vec2 texcoord_var;
out vec4 diffuse_var;
out vec2 stage_pixel;
out vec3 aperture;
out float extrusion;

uniform mat3 modelviewprojection;
uniform mat4 eye_vp;
uniform vec3 eye_position;
uniform float frame_distance;
uniform vec2 stage_size;
uniform float stage_distance;

void main(void)
{
  texcoord_var = texcoord;
  diffuse_var = diffuse;
  stage_pixel = position.xy;
  extrusion = 0.0;
  aperture = vec3(0, 0, 1);
  if (stage_size.x > 0.0)
  {
    // A 1.8 metre stage at 1.5 metres. Scale each plane about the
    // seated viewer so the original composition lines up at rest.
    float scale = 1.2 * stage_distance / max(stage_size.x, stage_size.y);
    vec3 local = vec3(position.xy - stage_size * 0.5, position.z);
    vec3 world = local * vec3(scale, -scale, scale);
    extrusion = -world.z;
    world.z -= stage_distance;
    // Project the eye ray onto the front opening. Keep this homogeneous
    // so the clip boundary also interpolates correctly across tile walls.
    if (stage_distance > frame_distance)
    {
      vec2 ray = world.xy - eye_position.xy;
      float depth = eye_position.z - world.z;
      vec2 hit = eye_position.xy * depth + ray * (eye_position.z + frame_distance);
      vec2 half_size = 0.6 * frame_distance * stage_size / max(stage_size.x, stage_size.y);
      aperture = vec3(hit / half_size, depth);
    }
    gl_Position = eye_vp * vec4(world, 1.0);
    if (position.z < 0.0)
      diffuse_var.rgb *= 0.48;
  }
  else
    gl_Position = vec4(vec3(position.xy, 1) * modelviewprojection, 1.0);
}

/* EOF */
