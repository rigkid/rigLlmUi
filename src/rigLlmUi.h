#pragma once

#include "core/pack/IPack.h"

namespace rigkit {

class LlmPanel;

/**
 * @brief LLM chat dock for apps that load **rigLlm** and **rigImGui**.
 * @details Usage: `packs->registerPack<rigLlmUi>()` after rigLlm and rigImGui. Adds a dockable
 * `LLM` window (View menu entry included) bound to the rigLlm agent chat. Engines come from leaf
 * packs such as **rigLlama** and **rigColibri**; this pack draws and drives, it never serves a
 * model itself. Without rigImGui or rigLlm it logs a warning and adds nothing.
 */
class rigLlmUi : public IPack {
  public:
	rigLlmUi();

	bool init() override;
	void setup() override;
	void cleanup() override;

  private:
	LlmPanel* m_panel = nullptr;
};

} // namespace rigkit
