// Из света – в цвет экрана.
@group(0) @binding(1) var picture: texture_2d<f32>;
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return sheet(i); }
@fragment fn fs(@builtin(position) at: vec4f) -> @location(0) vec4f { return vec4f(developed(textureLoad(picture, vec2i(at.xy), 0).rgb), 1); }
