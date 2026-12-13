# Engine 10: `gl_compatibility` Rendering, MultiMesh & GLES3 Mobile Shaders

**Document ID:** `ENG-10`  
**Module Paths:** `res://source/engine/rendering/pso_prewarmer.gd`, `multimesh_scatter.gd`, `environment_fx.gd`, `res://assets/shaders/`  
**Dependencies:** `STD-01`, `STD-03`, `ENG-09`

---

## 1. Tối Ưu Đường Ống Kết Xuất `gl_compatibility`

1. **`PsoPrewarmer`:** Gắn các `Material` thường trú lên `QuadMesh` ẩn và render qua 2 khung hình lúc Boot để trình điều khiển OpenGL ES 3.0 biên dịch và cache sẵn chương trình GLSL trước khi vào game.
2. **`MultiMeshScatter`:** Gộp toàn bộ cỏ, hoa, đá vụn theo từng ô `32m x 32m` vào `MultiMeshInstance3D` thông qua `RenderingServer.multimesh_allocate_data()` & `multimesh_instance_set_transform()`, giảm hàng nghìn node về 1 Draw Call mỗi cụm và tự động tắt khi bay cao `> 25m`.
3. **Quy Tắc GLSL Trên `gl_compatibility`:**
   * Dùng biến toàn cục `global uniform float wind_strength` và `global uniform vec2 wind_direction` (đồng bộ từ `project.godot`) để mọi cây cối lắc đồng bộ không tốn chi phí CPU.
   * Nước (`stylized_water.gdshader`) mặc định dùng **Vertex Color `COLOR.r` làm độ sâu bờ** (`use_depth_foam = false`) để tránh sao chép `DEPTH_TEXTURE` gây nghẽn Tile-Based GPU; chỉ bật `use_depth_foam = true` ở cấu hình cao khi tắt MSAA.

---

## 2. Mã Nguồn Shaders Chuẩn `gl_compatibility`

### 2.1. `res://assets/shaders/toon_mobile.gdshader`
```glsl
shader_type spatial;
render_mode cull_back, diffuse_toon, specular_toon;

uniform sampler2D albedo_tex : source_color, filter_linear_mipmap;
uniform vec4 tint_color : source_color = vec4(1.0, 1.0, 1.0, 1.0);
uniform vec4 rim_color : source_color = vec4(0.85, 0.92, 1.0, 1.0);
uniform float rim_power : hint_range(1.0, 8.0) = 3.5;

instance uniform float hit_flash : hint_range(0.0, 1.0) = 0.0;
instance uniform float freeze_amount : hint_range(0.0, 1.0) = 0.0;

void fragment() {
	vec4 tex = texture(albedo_tex, UV) * tint_color;
	vec3 base_col = tex.rgb;

	float ndotv = 1.0 - max(dot(NORMAL, VIEW), 0.0);
	float rim = pow(ndotv, rim_power);
	base_col += rim_color.rgb * rim * 0.35;

	vec3 ice_tint = vec3(0.45, 0.82, 1.0);
	base_col = mix(base_col, mix(base_col, ice_tint, 0.65) + vec3(0.15), freeze_amount);
	base_col = mix(base_col, vec3(1.0, 0.96, 0.9), hit_flash);

	ALBEDO = base_col;
	ROUGHNESS = mix(0.75, 0.2, freeze_amount);
}

void light() {
	float ndotl = dot(NORMAL, LIGHT);
	float toon_step = smoothstep(0.42, 0.52, ndotl);
	DIFFUSE_LIGHT += ALBEDO * LIGHT_COLOR * ATTENUATION * mix(0.45, 1.0, toon_step);
}
```

### 2.2. `res://assets/shaders/vegetation_wind.gdshader`
```glsl
shader_type spatial;
render_mode cull_disabled, diffuse_toon;

uniform sampler2D leaf_tex : source_color, filter_linear_mipmap;
uniform float alpha_cutoff : hint_range(0.0, 1.0) = 0.45;
uniform float sway_speed : hint_range(0.5, 6.0) = 2.4;

global uniform float wind_strength;
global uniform vec2 wind_direction;

void vertex() {
	vec3 world_origin = MODEL_MATRIX[3].xyz;
	float weight = clamp(1.0 - UV.y, 0.0, 1.0);
	float phase = TIME * sway_speed + world_origin.x * 0.45 + world_origin.z * 0.45;
	float wave = sin(phase) * wind_strength * weight * 0.35;
	VERTEX.x += wind_direction.x * wave;
	VERTEX.z += wind_direction.y * wave;
}

void fragment() {
	vec4 tex = texture(leaf_tex, UV);
	if (tex.a < alpha_cutoff) {
		discard;
	}
	ALBEDO = tex.rgb;
	ROUGHNESS = 0.85;
}
```

### 2.3. `res://assets/shaders/stylized_water.gdshader`
```glsl
shader_type spatial;
render_mode cull_back, blend_mix;

uniform sampler2D DEPTH_TEXTURE : hint_depth_texture, filter_linear_mipmap;
uniform sampler2D normal_map_a : hint_normal, filter_linear_mipmap;
uniform sampler2D normal_map_b : hint_normal, filter_linear_mipmap;

uniform bool use_depth_foam = false; // Mặc định false cho hiệu năng GL_Compatibility tối đa
uniform vec4 shallow_color : source_color = vec4(0.18, 0.68, 0.78, 0.78);
uniform vec4 deep_color : source_color = vec4(0.04, 0.24, 0.42, 0.94);
uniform vec4 foam_color : source_color = vec4(0.95, 0.98, 1.0, 0.92);
uniform float foam_depth_threshold : hint_range(0.1, 3.0) = 0.85;

void fragment() {
	vec2 uv_a = UV * 6.0 + vec2(TIME * 0.025, TIME * 0.018);
	vec2 uv_b = UV * 6.0 + vec2(-TIME * 0.018, TIME * 0.024);
	vec3 n_a = texture(normal_map_a, uv_a).rgb;
	vec3 n_b = texture(normal_map_b, uv_b).rgb;
	NORMAL_MAP = normalize(mix(n_a, n_b, 0.5));

	float water_depth = 2.0;
	if (use_depth_foam) {
		float raw_depth = texture(DEPTH_TEXTURE, SCREEN_UV).r;
		vec3 ndc = vec3(SCREEN_UV * 2.0 - 1.0, raw_depth * 2.0 - 1.0);
		vec4 view_pos = INV_PROJECTION_MATRIX * vec4(ndc, 1.0);
		view_pos.xyz /= view_pos.w;
		water_depth = max(0.0, VERTEX.z - view_pos.z);
	} else {
		water_depth = clamp(COLOR.r * 4.0, 0.0, 4.0);
	}

	float depth_factor = clamp(water_depth / 4.0, 0.0, 1.0);
	vec4 water_col = mix(shallow_color, deep_color, depth_factor);
	float foam_mask = 1.0 - smoothstep(0.0, foam_depth_threshold, water_depth);

	ALBEDO = mix(water_col.rgb, foam_color.rgb, foam_mask * foam_color.a);
	ALPHA = clamp(water_col.a + foam_mask * 0.25, 0.0, 1.0);
	ROUGHNESS = 0.12;
	SPECULAR = 0.65;
}
```
