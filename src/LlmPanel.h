#pragma once

#include <string>

#include "ImGuiPanel.h"
#include "LlmModels.h"

namespace rigkit {

class ILlmBackend;
class rigLlm;

/**
 * @brief Dockable LLM chat panel over the **rigLlm** trunk.
 * @details Usage: create it through the window manager (see **rigLlmUi**) and call bind() once.
 * Shows the backend picker with what actually runs (requested vs actual backend and device,
 * unavailable reason), the model picker, Start and Stop, the transcript, and the composer with
 * Allow or Deny for confirm-gated tools. Holds no engine and no history: both live in rigLlm.
 * Prompts are limited to the composer buffer (about 1000 characters).
 */
class LlmPanel : public ImGuiPanel {
  public:
	explicit LlmPanel(const std::string& title = "LLM");

	/** @brief Attach the trunk this panel drives. Call once, right after creation. */
	void bind(rigLlm* llm) { m_llm = llm; }
	/** @brief Detach before the trunk goes away. */
	void unbind() { m_llm = nullptr; }

	void renderContents() override;
	void renderFooter() override;
	float footerHeight() const override;

  private:
	void drawBackendBar();
	void drawModelStore(ILlmBackend* active);
	void drawTranscript();
	void drawComposer();

	rigLlm* m_llm = nullptr;
	char m_input[1024] = {};
	bool m_scrollToBottom = true;
	std::vector<LlmModelEntry> m_store;
	bool m_storeLoaded = false;
	bool m_favoritesOnly = false;
	char m_storeFilter[128] = {};
};

} // namespace rigkit
