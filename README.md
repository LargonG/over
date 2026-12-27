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

### Shadow mapping

Depth-based shadow mapping. 
- Directional light
- Point light (cubemap)
- Forward rendering

And other:
- Normal mapping
- Parallax mapping
- Bloom effect

<img width="1902" height="922" alt="изображение" src="https://github.com/user-attachments/assets/be1f9b5c-c9e3-48dc-b507-c930b9ee339c" />

<img width="1412" height="818" alt="изображение" src="https://github.com/user-attachments/assets/ac0b2565-3102-4f92-a634-03e50ac75300" />

#### With bloom
<img width="1782" height="948" alt="изображение" src="https://github.com/user-attachments/assets/1fc7d4b2-24aa-4f69-9dd0-60d580eccc43" />


## Over core/engine
_`C++17`, `OpenGL 3.0`, `glad`_

Legacy wrapper over OpenGL 3.0, single context.

_(Forward rendering in all examples below)_

### Atmosphere

_For more information see [`atmosphere`](atmosphere)_

[Atmosphere scattering algorithm from gpu gems 2](https://developer.nvidia.com/gpugems/gpugems2/part-ii-shading-lighting-and-shadows/chapter-16-accurate-atmospheric-scattering)

<img width="2523" height="1714" alt="изображение" src="https://github.com/user-attachments/assets/f7a88ff3-5549-495b-96e4-49318a925d9c" />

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

