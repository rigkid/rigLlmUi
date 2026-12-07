#include "rigLlmUi.h"

#include "core/RigKitEngine.h"
#include "core/pack/PackRegistry.h"
#include "LlmPanel.h"
#include "Mui.h"
#include "rigImGui.h"
#include "rigLlm.h"

#include <memory>
#include <spdlog/spdlog.h>

namespace rigkit {

rigLlmUi::rigLlmUi() : IPack("rigLlmUi") {}

bool rigLlmUi::init() {
	return true;
}

void rigLlmUi::setup() {
	auto* engine = getEngine();
	auto* llm = getPack<rigLlm>("rigLlm");
	if (!engine || !llm) {
		spdlog::warn("[rigLlmUi] rigLlm is not loaded - no LLM panel");
		return;
	}
	Mui* mui = authorMui(*engine);
	auto* wm = mui ? mui->getWindowManager() : nullptr;
	if (!wm) {
		spdlog::warn("[rigLlmUi] no Mui - skip LLM panel (need rigImGui)");
		return;
	}

	if (auto existing = wm->getWindow<LlmPanel>("LLM")) {
		m_panel = existing.get();
	} else {
		m_panel = wm->createWindow<LlmPanel>().get();
	}
	m_panel->bind(llm);

	if (auto* ui = engine->getUiManager()) {
		ui->registerViewAction("LLM", [wm]() {
			const bool vis = wm->getWindowVisibility("LLM");
			wm->setWindowVisible("LLM", !vis);
		});
	}
	wm->showWindow("LLM");
	spdlog::info("[rigLlmUi] setup - LLM panel registered");
}

void rigLlmUi::cleanup() {
	if (m_panel) {
		m_panel->unbind();
	}
	m_panel = nullptr;
}

} // namespace rigkit

namespace {
struct rigLlmUiRegistrar {
	rigLlmUiRegistrar() {
		rigkit::PackRegistry::instance().addFactory("rigLlmUi", []() {
			return std::shared_ptr<rigkit::IPack>(std::make_shared<rigkit::rigLlmUi>());
		});
	}
};
static rigLlmUiRegistrar rigLlmUi_auto_reg;
} // namespace
