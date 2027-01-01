# OVER project

Over is...
- Engine (core/engine)
- Catalog of rendering examples
- CV
- "Anthology" of rendering projects (mine, all of them)
- [OpenGL](https://learnopengl.com) tutorial realization
- Render test environment

## Owlet

_`C++20`; `OpenGL 4.6`; `glad2`._

Rendering 'engine', OOP wrapper over multi-context OpenGL DSA model.

### PBR pipeline (named as `shadow-mapping`)

#### PBR
- roughness & metalness params
- Normal Distribution Function - Trowbridge-Reitz GGX
- Geometry Function - Schlick GGX
- Fresnel equation

#### _Other algorithms_:
- Deferred shading
- Normal & Parallax mapping
- SSAO
- Bloom effect
- Depth-based shadow maps
- Directional & Point light on scene

#### Without PBR
<img width="1753" height="937" alt="image" src="https://github.com/user-attachments/assets/54490851-6c98-4890-8093-d0ad215a873b" />

#### With PBR
<img width="1552" height="956" alt="изображение" src="https://github.com/user-attachments/assets/96f2ba85-8f28-43e3-877c-d8204a053ebd" />


## Over core/engine
_`C++17`, `OpenGL 3.0`, `glad`_

Legacy wrapper over OpenGL 3.0, single context.

_(Forward rendering in all examples below)_

### Atmosphere

_For more information see [`atmosphere`](atmosphere)_

[Atmosphere scattering algorithm from gpu gems 2](https://developer.nvidia.com/gpugems/gpugems2/part-ii-shading-lighting-and-shadows/chapter-16-accurate-atmospheric-scattering)

<img width="2523" height="1714" alt="image" src="https://github.com/user-attachments/assets/f7a88ff3-5549-495b-96e4-49318a925d9c" />

### Features

_Tested use of (or implemented)_
- FrameBuffer: Texture, RenderBuffer
- Draw quad on full screen (off-screen shading)
- MSAA x4
- Gamma correction

_Controls_:
- Hold `Left-Shift` to change view mode
- Hold `Left-Control` to slow down camera
- Hold `Q` to change refraction to reflection
- Hold `Tab` to see normal vectors
- Hold `E` to blow up model (avg normal vectors of primitives are taken). Enter `R` to restore.
- Use `Y`, `H`, `G`, `J`, `B` and `N` to rotate model

<img width="2411" height="1412" alt="image" src="https://github.com/user-attachments/assets/87c86b73-4e26-40af-a30f-1ea8f29971bc" />

_For more information see [`features`](features)_

### Other

* Basics - first try of [OpenGL](learnopengl.com) tutorial
* Lighting - lighting chapter
* Fractal - first task on CS courses
* Models - model loading chapter
* Morphing - second task on CS courses

_Using_:
* ImGUI interface - `fractal` & `morphing`
* Phong light model - `morphing` & `lighting`
* mvp - all of them, actually, except `fractal`
* Interpolation function in `morphing`
* Model loading in `models` & `morphing`

<img width="2138" height="1365" alt="image" src="https://github.com/user-attachments/assets/8efef666-3c49-4ec0-a919-1b4a19d037f8" />

