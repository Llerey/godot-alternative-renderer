#[vertex]

#version 450

#VERSION_DEFINES

#ifdef USE_MULTIVIEW
#extension GL_EXT_multiview : enable
#endif

void main() {
	vec2 base_arr[3] = vec2[](vec2(-1.0, -1.0), vec2(-1.0, 3.0), vec2(3.0, -1.0));
	gl_Position = vec4(base_arr[gl_VertexIndex], 0.0, 1.0);
}

#[fragment]

#version 450

#VERSION_DEFINES

#ifdef USE_MULTIVIEW
#extension GL_EXT_multiview : enable
layout(set = 0, binding = 0) uniform sampler2DArray source_color;
#else /* USE_MULTIVIEW */
layout(set = 0, binding = 0) uniform sampler2D source_color;
#endif /* USE_MULTIVIEW */

#ifdef SPLIT_RG
layout(location = 0) out vec2 frag_color;
#else
layout(location = 0) out uint frag_color;
#endif

layout(push_constant, std430) uniform Params {
	float max_texel_factor;
	float res1;
	vec2 target_size;
}
params;

void main() {
	// Address the center of each shading-rate tile explicitly. The source
	// can have a different resolution from the device's rate attachment.
	ivec2 size = textureSize(source_color, 0).xy;
	ivec2 texel = min(ivec2(gl_FragCoord.xy * vec2(size) / params.target_size), size - 1);
#ifdef USE_MULTIVIEW
	vec4 color = texelFetch(source_color, ivec3(texel, int(gl_ViewIndex)), 0);
#else
	vec4 color = texelFetch(source_color, texel, 0);
#endif

#ifdef SPLIT_RG
	// Density map for VRS according to VK_EXT_fragment_density_map, we can use as is.
	frag_color = max(vec2(1.0f) - color.rg, vec2(1.0f / 255.0f));
#else
	// Output image shading rate image for VRS according to VK_KHR_fragment_shading_rate.
	color.r = clamp(floor(color.r * params.max_texel_factor + 0.1), 0.0, params.max_texel_factor);
	color.g = clamp(floor(color.g * params.max_texel_factor + 0.1), 0.0, params.max_texel_factor);

	// Note 1x4, 4x1, 1x8, 8x1, 2x8 and 8x2 are not supported:
	if (color.r < (color.g - 1.0)) {
		color.r = color.g - 1.0;
	}
	if (color.g < (color.r - 1.0)) {
		color.g = color.r - 1.0;
	}

	// Encode to frag_color;
	frag_color = int(color.r + 0.1) << 2;
	frag_color += int(color.g + 0.1);
#endif
}
