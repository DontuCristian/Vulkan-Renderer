# Realtime Vulkan Renderer
Author: Dontu Cristian [ClickMe](https://github.com/Howest-DAE-GD/graphics-programming-2-vulkan-project-DontuCristian)

This project is a real-time rendering engine. It uses the Vulkan SDK and some modern Vulkan2 features like Dynamic Vertex Input and Dynamic Rendering;

## Features
### Scene Loading:
GLTF model loading, right now the only tested scene is Sponza
OBJ model loading (though that might not be supported anymore due to the switch to GLTF)
### Modular Pipeline:
Clean separation of Vulkan objects and rendering stages (pipeline, descriptor sets, command buffers, etc.).
### Deffered Rendering
The renderer uses a deffered pipeline setup with a depth prepass, a gbuffer pass, a lighting pass and a post processing pass
#### From: 
<img width="827" height="592" alt="image" src="https://github.com/user-attachments/assets/e6b8a736-15ae-4508-b6bb-64eedc6deefd" />
<img width="848" height="589" alt="image" src="https://github.com/user-attachments/assets/80394ff3-27ff-47e6-be67-bab334c15a6e" />
<img width="846" height="589" alt="image" src="https://github.com/user-attachments/assets/75dfa341-cf22-4371-8ff2-bd20bce7fbc9" />

#### To:
<img width="844" height="587" alt="image" src="https://github.com/user-attachments/assets/71f39d4b-3deb-43de-92b5-45c848f7b3e0" />

### Physically-Based Rendering (PBR):
The Renderer supports objects with Albedo, Normal and MetallnessRoughness maps
The Renderer calculates the normals in world space and uses that for lighting calculations
### Lighting:
Supports directional and point lights, which can be added into the Scene directly from C++
HDR Tone Mapping, the ligthing output is in HDR format the gets converted into LDR
Physically based exposure
## What I still hope to finish in the following weeks:
### ImageBasedLighting
### ShadowMapping
