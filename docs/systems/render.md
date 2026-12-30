# render

Owner of the renderer, sun, sky, fog, post-processing, weather particles, pooled lights and the material library. Runs first (order 1).

## Materials: how to use them
- `materials.get(name)` returns one shared `MeshStandardMaterial`. Never mutate it. Cast/receive shadow flags stay on your meshes.
- **You do not need UVs.** Library materials project themselves from position in metres (walls stay aligned at any heading, scaled boxes do not
  stretch), so plain `BoxGeometry` and merged geometry look right. Ground materials (grass dirt mud asphalt gravel sand rock water) use world
  position; the rest use object-local position times object scale, so they do not swim on moving or skinned objects.
  Exceptions that use your UVs 0..1: `foliage` (alpha-tested leaf spray card), `glass_lit` (one lit window per 0..1), `paper`.
- `materials.tinted(name, hex)` returns a cached shared material that *becomes* that colour (texture detail kept). Use few distinct colours.
- `materials.variant(name, opts)` cached by content: `{color, vertexColors, side, roughness, metalness, opacity, transparent, scale, uv:true, space:'local'|'world',
  noWet:true, emissive, emissiveIntensity, flat, wind, polygonOffset, depthWrite}`. `scale` multiplies texel density. `vertexColors:true` multiplies the
  texture by geometry colours: the best way to give merged buildings many colours with one draw call.
- `materials.textures(name)` -> `{map, nr, tile}` for custom splat shaders: map = sRGB albedo with AO in alpha, nr = normal.xy, roughness, metalness.
- Do not make your own `scene.fog`, `scene.background`, `scene.environment`, hemisphere/ambient light or tone mapping: all are set here.
- Any built-in three material automatically gets height fog, sky-coloured haze, cloud shadows, rain wetness, snow and dark interiors
  (a top-down roof map blocks sky light, rain and wetness under anything solid). Set `material.defines={NO_WEATHER:1}` to opt out of wet/snow.
- `ShaderMaterial` users: `fog:true`, merge `THREE.UniformsLib.fog`, include the `fog_*` chunks, and output linear colour followed by
  `#include <tonemapping_fragment>` and `#include <colorspace_fragment>`.
