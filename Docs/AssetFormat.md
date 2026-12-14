# Asset and scene formats

## G71A version 1

All scalar fields are unsigned little-endian. The fixed header is 48 bytes. One payload occupies the rest of the file. The runtime validates magic, version, kind, offset, nonzero ID, exact bounded size and both CRCs. The compiler derives the ID from the source bytes. CRC detects accidental corruption and does not authenticate provenance.

| Offset | Bytes | Contents |
|---:|---:|---|
|0|4|ASCII G71A|
|4|4|Version 1|
|8|4|Kind 1 GLB, 2 glTF JSON, 3 scene.bin, 4 surfaces.bin, 5 collision71.bin|
|12|4|Payload offset 48|
|16|8|Payload length|
|24|16|First 16 bytes of source SHA-256|
|40|4|CRC-32 of payload|
|44|4|CRC-32 of header bytes 0 through 43|

Use python Tools/AssetCompiler/compile_asset.py input.glb output.g71. Destinations must be new. A wrapped text glTF still refers to its companion files beside the container. Relative references must remain under that folder. Data URIs use base64. The reader caps file size at 2 GiB and copies input into owned storage. The .g71 envelope does not precompile GPU objects.

## Legacy inputs

- scene.bin starts with uint32 joint count and expanded vertex count. Each 56-byte vertex contains little-endian float32 position XYZ, normal XYZ, UV, tint RGBA, material code and one-based rigid joint index. Joint zero indicates static geometry. Each named clip has float32 seconds, followed by 32 sample frames of three affine float4 rows for every joint. Only this compatibility reader uses the old 32-sample layout. It uses no 32-joint ceiling.
- surfaces.bin is slice-major BGRA8, five mip levels per slice from 1024 down to 64, 38 slices for this project. The GPU uploader respects device row pitch.
- collision71.bin contains world-space triangles, nine float32 values each. The two supplied collider meshes are combined without translation or rescaling.

## Scene schema

Paths are relative to the definition. Geometry defaults to the legacy format. Use format gltf for GLB, glTF JSON or equivalent G71 input. Each instance selects first and count in the original expanded stream, a material recipe and a visible flag. Reuse an identical range to share geometry. Optional translation, rotation XYZW, scale or matrix, maxDistance and lod with first, count and distance are supported for legacy instances. The native glTF path uses node and primitive indices with an optional material override. It can select multiple nodes from a single document.

The states table maps idle, walk and run to sequences of clip names. Optional loop, speed, fade and events control playback. Each event has time in seconds greater than zero and at most the sequence duration, plus a name. The legacy clips array also sets binary decoding order. Keep the two roles distinct. A static imported asset may use an empty states table. Native materials use one UV set in the shader. Extra imported attributes remain available to offline processing.

Spawn, heading, body dimensions, slope limit in degrees, walk/run speeds, gravity and step height are external. Camera pitch is degrees, field of view is radians. Lighting includes directional offset, shadow framing, ambient RGB, exposure, point lights, sky and a contact region. Ground records low/high soil blend heights, path center and width. A camera position is derived from player focus, heading and zoom. See Scenes/Courtyard.json for every required field.
