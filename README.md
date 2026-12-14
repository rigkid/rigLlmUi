# rigLlmUi

Dockable **LLM** chat panel over **rigLlm**. It draws and drives; it never serves a model, and it
holds neither history nor tools (both live on the trunk).

## Usage

Depend on **rigLlmUi** (pulls **rigImGui** and **rigLlm**) and register it after both:

```cpp
packs->registerPack<rigkit::rigImGui>();
packs->registerPack<rigkit::rigLlmComponent>();
packs->registerPack<rigkit::rigLlm>();
packs->registerPack<rigkit::rigLlama>();   // any leaf that registers an ILlmBackend
packs->registerPack<rigkit::rigLlmUi>();
```

A `LLM` window appears (View menu entry included). Without **rigImGui** or **rigLlm** the pack logs a
warning and adds nothing.

## What the panel shows

- Backend picker (Automatic or one backend), with `(unavailable)` for ones that cannot start.
- Requested vs actual backend and device, the status or unavailable reason, tokens per second.
- Model picker (the backend's own model list), Start or Load model, Stop.
- Shared model store (a collapsed section): the `.gguf` files in the shared `llm` folder, indexed by
  the rigAssetLib catalog through `llmCatalogModels`. Filter by name, favorites only, a favorite
  toggle shared with other apps, and Load. Load starts the active backend when it is **llama**
  (llama.cpp reads GGUF paths); when the backend reads a different Models Folder than the shared
  one, Load reports the file as not found.
- Transcript, composer, Cancel and Clear, and Allow or Deny for confirm-gated tools.

## Limits

- One shared conversation (`rigLlm::chat()`).
- Prompts are limited to about 1000 characters (fixed composer buffer).
- No model download UI: models come from the shared store (**rigColibri** has its own installer dock).
- Does not add tools. Apps register theirs on `rigLlm::chat()`.

## Pi / rebuild

Panel only: no per-frame allocation beyond the transcript snapshot, no heavy dependencies. **Pi risk**
belongs to the backend you start, not to this pack.

[API/docs](https://rigkid.github.io/rigLlmUi/)

