# MechLoop / Sim

Ambiente collaborativo di simulazione e ispezione 3D costruito su **Vulkan 1.3**, **C++20**, **Dear ImGui** e **Win32 API**, progettato per ospitare un viewport 3D offscreen integrato nel layout dockable dell'editor.

## Anteprima

| Viewport 3D & Docking UI | Stato Iniziale / Scena |
| :---: | :---: |
| ![Viewport 3D e interfaccia ImGui](doc/img/img-4.png) | ![Scena 3D di riferimento](doc/img/img-0.png) |

## Caratteristiche principali

- **Rendering 3D offscreen (Vulkan 1.3):** utilizzo di *dynamic rendering* e `ViewportRt` (`VK_FORMAT_R8G8B8A8_UNORM` + `VK_FORMAT_D32_SFLOAT`) con ricreazione automatica su resize della swapchain.
- **Pipeline doppia (`Pipeline3D`):**
  - Pipeline solida (`VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST`) con backface culling e depth write attivo.
  - Pipeline linee (`VK_PRIMITIVE_TOPOLOGY_LINE_LIST`) con `depthWriteEnable = VK_FALSE` e blending alpha per evitare occlusioni indesiderate.
  - Spazio ID separato per mesh triangolari (da `1`) e mesh di linee (da `1,000,000`) per prevenire collisioni in `drawList`.
- **Griglia stile Blender:** generazione procedurale sul piano `Y = 0` con linee secondarie, principali e assi di riferimento colorati.
- **Integrazione Dear ImGui:** binding del `VkImage` offscreen tramite `ImGui_ImplVulkan_AddTexture`, dockspace persistente e pannelli *Viewport 3D*, *Controller Editor*, *Inspector / Plant* e *Console*.
- **Camera orbitale su `(0, 0, 0)`:** navigazione sferica vincolata all'origine con gestione del focus/hover del viewport e rispetto della cattura input di ImGui.

## Controlli (Viewport 3D)

| Azione | Controllo |
| :--- | :--- |
| Orbita attorno a `(0, 0, 0)` | Tasto destro + trascinamento |
| Zoom | Rotella del mouse |
| Spostamento / regolazione rapida | `W` `A` `S` `D` / `Q` `E` (quando il viewport è sotto il cursore e ImGui non cattura la tastiera) |

## Architettura del progetto

- `src/core/3DEngine.hpp` / `3DEngine.cpp`: stato camera, trasformazioni, `RenderItem`, `FrameData` e costruzione delle matrici view/projection.
- `src/render/scene/pipeline3D.hpp` / `pipeline3D.cpp`: gestione shader SPIR-V, push constants, upload buffer (`uploadMesh`, `uploadLines`) e registrazione dei draw call.
- `src/render/scene/viewportRt.hpp` / `viewportRt.cpp`: render target offscreen e transizioni di layout.
- `src/render/VulkanRender.hpp` / `VulkanRender.cpp`: ciclo Win32/Vulkan, swapchain, `WindowProc`, camera orbitale e `buildScene()`.
- `src/render/VulkanImGui.cpp`: inizializzazione ImGui, docking layout e gestione descriptor texture.
- `src/shaders/build/`: shader compilati `scene3d.vert.spv` e `scene3d.frag.spv`.

## Compilazione ed esecuzione

### Prerequisiti
- Compilatore C++20 compatibile con Windows (MSVC / Clang)
- Vulkan SDK (1.3+)
- Ninja (o sistema di build configurato)
- GLSL compiler (`glslc`) per rigenerare gli `.spv` se modifichi gli shader

### Build
1. Assicurati che gli shader siano compilati in `src/shaders/build/scene3d.vert.spv` e `src/shaders/build/scene3d.frag.spv`.
2. Compila il target con Ninja dalla directory di build configurata.
3. Avvia `MechLoop.exe` impostando la working directory sulla radice del repository (così i percorsi relativi degli shader risultano validi).

### Diagnostica
- Per verificare eventuali warning o errori Vulkan a runtime, abilita i validation layers (`VK_LAYER_KHRONOS_validation`) e controlla l'output di debug / pannello *Console*.

## Note di sviluppo

- Mantieni `lineWidth = 1.0f` su `linePipeline_` per garantire compatibilità cross-driver.
- Aggiorna `viewportHovered_` subito dopo `ImGui::Image(...)` dentro `drawImGuiLayout()` per evitare che il drag della camera interferisca con i pannelli dockati.