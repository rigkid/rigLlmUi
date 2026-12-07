#include "LlmPanel.h"

#include <imgui.h>
#include <cctype>
#include <cstring>
#include <string>
#include <vector>

#include "core/util/AppPaths.h"
#include "ILlmBackend.h"
#include "LlmChat.h"
#include "LlmModels.h"
#include "SelectableText.h"
#include "rigLlm.h"

namespace rigkit {
namespace {

const char* prefixFor(LlmTranscriptLine::Kind kind) {
	switch (kind) {
	case LlmTranscriptLine::Kind::User:
		return "You: ";
	case LlmTranscriptLine::Kind::Assistant:
		return "";
	case LlmTranscriptLine::Kind::Thought:
		return "[thinking] ";
	case LlmTranscriptLine::Kind::Tool:
		return "[tool] ";
	case LlmTranscriptLine::Kind::Error:
		return "[error] ";
	case LlmTranscriptLine::Kind::System:
	default:
		return "* ";
	}
}

bool hasText(const char* text) {
	for (; *text; ++text) {
		if (*text != ' ' && *text != '\t' && *text != '\n' && *text != '\r') {
			return true;
		}
	}
	return false;
}

} // namespace

LlmPanel::LlmPanel(const std::string& title) : ImGuiPanel(title) {
	m_category = "AI";
}

void LlmPanel::drawBackendBar() {
	auto backends = m_llm->backends();
	if (backends.empty()) {
		ImGui::TextWrapped("No LLM backend is registered. Add a leaf pack such as rigLlama.");
		return;
	}

	ILlmBackend* active = m_llm->activeBackend();
	LlmPrefs& prefs = m_llm->prefs();
	const std::string activeLabel = active ? active->status().label : std::string();

	ImGui::SetNextItemWidth(220.f);
	if (ImGui::BeginCombo("Backend", activeLabel.empty() ? "(none)" : activeLabel.c_str())) {
		if (ImGui::Selectable("Automatic", prefs.backend.empty())) {
			m_llm->setActiveBackend({});
		}
		for (ILlmBackend* b : backends) {
			const auto st = b->status();
			const std::string text = st.label + (st.available ? "" : " (unavailable)");
			if (ImGui::Selectable(text.c_str(), prefs.backend == b->id())) {
				m_llm->setActiveBackend(b->id());
			}
		}
		ImGui::EndCombo();
	}
	if (!active) {
		return;
	}

	const LlmBackendStatus st = active->status();
	const std::string requested = st.requestedBackend.empty() ? "auto" : st.requestedBackend;
	const std::string actual = st.actualBackend.empty() ? "unavailable" : st.actualBackend;
	ImGui::TextDisabled("asked: %s   running on: %s%s%s", requested.c_str(), actual.c_str(),
						st.actualDevice.empty() ? "" : " / ", st.actualDevice.c_str());
	if (!st.detail.empty()) {
		selectableTextWrapped("##llm_status_detail", st.detail);
	}
	if (st.lastTokPerSec > 0.0) {
		ImGui::TextDisabled("%.1f tokens/s", st.lastTokPerSec);
	}

	const std::vector<std::string> models = active->modelChoices();
	if (models.empty()) {
		ImGui::TextDisabled("No models found in the shared model store (lane: llm).");
	} else {
		std::string selected = prefs.model;
		bool known = false;
		for (const auto& m : models) {
			known = known || m == selected;
		}
		if (!known) {
			selected = st.loadedModel.empty() ? models.front() : st.loadedModel;
		}
		ImGui::SetNextItemWidth(320.f);
		if (ImGui::BeginCombo("Model", selected.c_str())) {
			for (const auto& m : models) {
				if (ImGui::Selectable(m.c_str(), m == selected)) {
					prefs.model = m;
					selected = m;
				}
			}
			ImGui::EndCombo();
		}

		const bool sameModel = st.running && st.loadedModel == selected;
		ImGui::BeginDisabled(st.pending || !st.available || sameModel);
		if (ImGui::Button(st.running ? "Load model" : "Start")) {
			active->start(selected);
		}
		ImGui::EndDisabled();
		ImGui::SameLine();
		ImGui::BeginDisabled(!st.running && !st.pending);
		if (ImGui::Button("Stop")) {
			active->stop();
		}
		ImGui::EndDisabled();
	}
	drawModelStore(active);
	ImGui::Separator();
}

void LlmPanel::drawModelStore(ILlmBackend* active) {
	if (!ImGui::CollapsingHeader("Shared model store")) {
		return;
	}
	const std::string dir = AppPaths::getSharedModelsDir("llm");
	selectableText("##llm_store_dir", dir, true);
	if (ImGui::Button("Refresh") || !m_storeLoaded) {
		m_store = llmCatalogModels(dir, {".gguf"});
		m_storeLoaded = true;
	}
	ImGui::SameLine();
	ImGui::Checkbox("Favorites only", &m_favoritesOnly);
	ImGui::SetNextItemWidth(-1.f);
	ImGui::InputTextWithHint("##llm_store_filter", "Filter by name", m_storeFilter,
							 sizeof(m_storeFilter));
	if (m_store.empty()) {
		ImGui::TextDisabled("No .gguf files here. Put a model in the folder above, then Refresh.");
		return;
	}

	// Load hands the file to llama.cpp, which reads GGUF paths. Other backends list their own ids.
	const bool canLoad = active && active->id() == "llama" && active->status().available &&
						 !active->status().pending;
	std::string filter = m_storeFilter;
	for (char& c : filter) {
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	ImGui::BeginChild("llm_store", ImVec2(0.f, 140.f), true);
	for (LlmModelEntry& entry : m_store) {
		if (m_favoritesOnly && !entry.favorite) {
			continue;
		}
		std::string lower = entry.label;
		for (char& c : lower) {
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		}
		if (!filter.empty() && lower.find(filter) == std::string::npos) {
			continue;
		}
		ImGui::PushID(entry.id.c_str());
		bool fav = entry.favorite;
		if (ImGui::Checkbox("Fav", &fav)) {
			if (llmSetModelFavorite(dir, entry.id, fav)) {
				entry.favorite = fav;
			}
		}
		ImGui::SameLine();
		ImGui::BeginDisabled(!canLoad);
		if (ImGui::Button("Load")) {
			active->start(entry.path);
		}
		ImGui::EndDisabled();
		ImGui::SameLine();
		ImGui::TextUnformatted(entry.label.c_str());
		ImGui::PopID();
	}
	ImGui::EndChild();
}

void LlmPanel::drawTranscript() {
	LlmChat& chat = m_llm->chat();
	const auto lines = chat.transcriptSnapshot();
	const float height = ImGui::GetContentRegionAvail().y;
	ImGui::BeginChild("llm_transcript", ImVec2(0, height > 40.f ? height : 40.f), true);
	for (size_t i = 0; i < lines.size(); ++i) {
		ImGui::PushID(static_cast<int>(i));
		selectableTextWrapped("##llm_line", std::string(prefixFor(lines[i].kind)) + lines[i].text);
		ImGui::PopID();
	}
	if (m_scrollToBottom || chat.busy()) {
		ImGui::SetScrollHereY(1.0f);
		m_scrollToBottom = false;
	}
	ImGui::EndChild();
}

void LlmPanel::drawComposer() {
	LlmChat& chat = m_llm->chat();
	if (chat.hasPendingWrite()) {
		const auto pending = chat.pendingWrite();
		ImGui::TextWrapped("Allow %s: %s", pending.name.c_str(), pending.summary.c_str());
		if (ImGui::Button("Allow")) {
			chat.answerPendingWrite(true);
		}
		ImGui::SameLine();
		if (ImGui::Button("Deny")) {
			chat.answerPendingWrite(false);
		}
		return;
	}

	ImGui::SetNextItemWidth(-130.f);
	const bool submitted = ImGui::InputText("##llm_input", m_input, sizeof(m_input),
											ImGuiInputTextFlags_EnterReturnsTrue);
	ImGui::SameLine();

	ILlmBackend* active = m_llm->activeBackend();
	const bool ready = active && active->status().ready;
	const bool canSend = ready && !chat.busy() && hasText(m_input);
	if ((ImGui::Button("Send") || submitted) && canSend) {
		const std::string text = m_input;
		m_input[0] = '\0';
		m_scrollToBottom = true;
		chat.sendUser(text);
		ImGui::SetKeyboardFocusHere(-1);
	}
	ImGui::SameLine();
	if (chat.busy()) {
		if (ImGui::Button("Cancel")) {
			chat.cancel();
		}
	} else if (ImGui::Button("Clear")) {
		chat.reset();
	}
}

void LlmPanel::renderContents() {
	if (!m_llm) {
		ImGui::TextDisabled("rigLlm is not loaded.");
		return;
	}
	drawBackendBar();
	drawTranscript();
}

void LlmPanel::renderFooter() {
	if (!m_llm) {
		return;
	}
	drawComposer();
}

float LlmPanel::footerHeight() const {
	if (!m_llm) {
		return 0.f;
	}
	return m_llm->chat().hasPendingWrite() ? 64.f : 36.f;
}

} // namespace rigkit
