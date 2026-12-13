#include "ArdaUI/ArdaUI.h"
#include <algorithm>
#include <misc/cpp/imgui_stdlib.h>

namespace Arda {

namespace {
bool ShowDatasetPopup(const char *popupLabel,
                      const std::vector<std::string> &allDatasets,
                      std::unordered_set<std::string> &activeDatasets) {
  bool changed = false;

  if (ImGui::BeginPopupModal(popupLabel, nullptr,
                             ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::Text("Select Datasets:");
    ImGui::Separator();

    for (const auto &dataset : allDatasets) {
      const auto &key = dataset;
      bool isActive = activeDatasets.contains(key);

      // Visual style
      if (isActive) {
        ImGui::PushStyleColor(ImGuiCol_Text,
                              ImVec4(0.2f, 1.0f, 0.2f, 1.0f)); // green
      } else {
        ImGui::PushStyleColor(ImGuiCol_Text,
                              ImVec4(0.7f, 0.7f, 0.7f, 1.0f)); // grey
      }

      // Toggle on click
      if (ImGui::Selectable(key.c_str(), isActive,
                            ImGuiSelectableFlags_NoAutoClosePopups)) {
        if (isActive) {
          activeDatasets.erase(key);
        } else {
          activeDatasets.insert(key);
        }
        changed = true;
      }

      ImGui::PopStyleColor();
    }

    ImGui::Separator();
    if (ImGui::Button("Close")) {
      ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
  }

  return changed;
}

} // namespace

void ArdaUI::showCultureTab(Fwg::Cfg &cfg) {
  if (Fwg::UI::Elements::BeginSubTabItem(
          "Culture", !currentGenerator().hasCultureData())) {
    if (!cultureEditor.sidecarPath)
      cultureEditor.sidecarPath = cfg.mapsPath + "world/cultureGroups.txt";
    auto &cultureGroupStatePath = *cultureEditor.sidecarPath;
    auto &cultureGroupStateStatus = cultureEditor.status;
    auto &activeDatasets = cultureEditor.activeDatasets;
    auto &datasetNames = cultureEditor.datasetNames;
    auto synchronize = [&](const std::shared_ptr<CultureGroup> &group,
                           const std::shared_ptr<LanguageGroup> &language) {
      activeDatasets.clear();
      if (language)
        for (const auto &name : language->mergedDataset.influences)
          activeDatasets.insert(name);
      cultureEditor.cultureGroup = group;
      cultureEditor.languageGroup = language;
    };
    auto selectedRegion = getSelectedRegion();
    auto selectedCulture = selectedRegion && selectedRegion->isLand()
                               ? selectedRegion->getPrimaryCulture()
                               : nullptr;
    auto selectedGroup =
        selectedCulture ? selectedCulture->cultureGroup : nullptr;
    auto selectedLanguage =
        selectedGroup ? selectedGroup->getLanguageGroup() : nullptr;
    const bool targetChanged =
        cultureEditor.cultureGroup.lock() != selectedGroup ||
        cultureEditor.languageGroup.lock() != selectedLanguage;
    if (targetChanged || !selectedLanguage) {
      synchronize(selectedGroup, selectedLanguage);
      datasetNames.clear();
      if (ImGui::BeginPopupModal("DatasetPopup", nullptr,
                                 ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
      }
    }
    if (uiContext.tabSwitchEvent(true)) {
      uiContext.imageContext.updateImage(
          0, currentGenerator().hasCultureData()
                 ? Arda::Gfx::displayCultureGroups(
                       currentGenerator().ardaData.areaData.provinces)
                 : Fwg::Gfx::Image{});
      uiContext.imageContext.updateImage(1, Fwg::Gfx::Image());
    }
    Fwg::UI::PrerequisiteGuard guard{
        Arda::PrerequisiteChecker::canLoadCultures(currentGenerator())};
    if (guard.ready()) {
      {
        Fwg::UI::PrerequisiteGuard generationGuard{
            Arda::PrerequisiteChecker::canGenerateCultures(currentGenerator())};
        if (Fwg::UI::Elements::ImportantStepButton("Generate Culture Data",
                                                   ImVec2(220, 0))) {
          uiContext.asyncContext.runAsync(
              [this]() { return currentGenerator().genCultureData(); },
              [this](Fwg::UI::TaskResult::Outcome) {
                cultureEditor.status.clear();
              });
        }
      }

      ImGui::Spacing();
      ImGui::SeparatorText("Selected Culture Details");

      if (currentGenerator().ardaData.areaData.regions.size()) {
        auto modifiableState = selectedRegion;
        if (modifiableState != nullptr && modifiableState->isLand()) {
          auto primaryCulture = modifiableState->getPrimaryCulture();
          if (primaryCulture != nullptr) {
            auto cultureGroup = primaryCulture->cultureGroup;
            auto languageGroup = cultureGroup->getLanguageGroup();
            if (languageGroup == nullptr) {
              ImGui::TextColored(ImVec4(0.8f, 0.2f, 0.2f, 1.0f),
                                 "Language generator not initialized");
              ImGui::EndTabItem();
              return;
            }
            auto language = primaryCulture->language;

            // Culture info grid
            {
              Fwg::UI::Elements::GridLayout grid(2, scaled(180.0f),
                                                 scaled(12.0f));

              grid.AddText("Culture", "%s", primaryCulture->name.c_str());
              grid.AddText("Culture Group", "%s", cultureGroup->name.c_str());
              grid.AddText("Language", "%s", language->name.c_str());
              grid.AddText("Language Group", "%s", languageGroup->name.c_str());
            }

            ImGui::Spacing();

            if (Fwg::UI::Elements::Button("Edit Language", false,
                                          ImVec2(150, 0))) {
              synchronize(cultureGroup, languageGroup);
              datasetNames = currentGenerator().getLanguageDatasetNames();
              ImGui::OpenPopup("DatasetPopup");
            }

            ImGui::Spacing();
            ImGui::SeparatorText("Example Names");

            // generate a few random words to show in a table
            if (ImGui::BeginTable("ExampleNames", 5,
                                  ImGuiTableFlags_Borders |
                                      ImGuiTableFlags_RowBg)) {
              ImGui::TableSetupColumn("City Names");
              ImGui::TableSetupColumn("Male Names");
              ImGui::TableSetupColumn("Female Names");
              ImGui::TableSetupColumn("Surnames");
              ImGui::TableSetupColumn("Other Names");
              ImGui::TableHeadersRow();

              constexpr int rows = 10;

              for (int i = 0; i < rows; i++) {
                ImGui::TableNextRow();

                ImGui::TableSetColumnIndex(0);
                if (i < language->cityNames.size())
                  ImGui::TextUnformatted(language->cityNames[i].c_str());

                ImGui::TableSetColumnIndex(1);
                if (i < language->maleNames.size())
                  ImGui::TextUnformatted(language->maleNames[i].c_str());

                ImGui::TableSetColumnIndex(2);
                if (i < language->femaleNames.size())
                  ImGui::TextUnformatted(language->femaleNames[i].c_str());

                ImGui::TableSetColumnIndex(3);
                if (i < language->surnames.size())
                  ImGui::TextUnformatted(language->surnames[i].c_str());

                ImGui::TableSetColumnIndex(4);
                if (i < language->names.size())
                  ImGui::TextUnformatted(language->names[i].c_str());
              }

              ImGui::EndTable();
            }

            if (ShowDatasetPopup("DatasetPopup", datasetNames,
                                 activeDatasets)) {
              std::vector<std::string> datasetsToUse;
              for (const auto &ds : activeDatasets) {
                datasetsToUse.push_back(ds);
              }
              std::sort(datasetsToUse.begin(), datasetsToUse.end());
              if (!currentGenerator().replaceCultureGroupLanguage(
                      cultureGroup, datasetsToUse)) {
                activeDatasets.clear();
                for (const auto &name : languageGroup->mergedDataset.influences)
                  activeDatasets.insert(name);
              } else {
                synchronize(cultureGroup, cultureGroup->getLanguageGroup());
              }
            }
          } else {
            ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f),
                               "Click a region to view culture details");
          }
        } else {
          ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f),
                             "Click a land region to view culture details");
        }
      }

      ImGui::Spacing();
      ImGui::SeparatorText("Load Custom Cultures");

      if (uiContext.triggeredDrag) {
        cultureEditor.status.clear();
        if (currentGenerator().loadCultures(
                readImportImage(uiContext.draggedFile, cfg))) {
          uiContext.imageContext.updateImage(
              0, Arda::Gfx::displayCultureGroups(
                     currentGenerator().ardaData.areaData.provinces));
          uiContext.imageContext.updateImage(1, Fwg::Gfx::Image());
        }
        uiContext.triggeredDrag = false;
        uiContext.imageContext.resetTexture();
      }

      ImGui::Spacing();
      ImGui::SeparatorText("Culture Group Sidecar");
      ImGui::SetNextItemWidth(scaled(360.0f));
      ImGui::InputText("##cultureGroupStatePath", &cultureGroupStatePath);
      ImGui::SameLine();
      {
        Fwg::UI::PrerequisiteGuard saveGuard{
            Arda::PrerequisiteChecker::canSaveCultureGroupState(
                currentGenerator())};
        if (ImGui::Button("Save State")) {
          cultureGroupStateStatus =
              currentGenerator().saveCultureGroupState(cultureGroupStatePath)
                  ? "Culture-group state saved."
                  : "Could not save culture-group state.";
        }
      }
      ImGui::SameLine();
      {
        Fwg::UI::PrerequisiteGuard loadGuard{
            Arda::PrerequisiteChecker::canLoadCultureGroupState(
                currentGenerator())};
        if (ImGui::Button("Load State")) {
          if (currentGenerator().loadCultureGroupState(cultureGroupStatePath)) {
            uiContext.imageContext.updateImage(
                0, Arda::Gfx::displayCultureGroups(
                       currentGenerator().ardaData.areaData.provinces));
            uiContext.imageContext.resetTexture();
            synchronize(selectedGroup, selectedGroup
                                           ? selectedGroup->getLanguageGroup()
                                           : nullptr);
            cultureGroupStateStatus = "Culture-group state loaded.";
          } else {
            cultureGroupStateStatus =
                "Could not load state; check the file and "
                "current culture groups.";
          }
        }
      }
      if (!cultureGroupStateStatus.empty())
        ImGui::TextUnformatted(cultureGroupStateStatus.c_str());
    }
    ImGui::EndTabItem();
  }
}

void ArdaUI::showReligionTab() {
  if (Fwg::UI::Elements::BeginSubTabItem("Religion")) {
    if (uiContext.tabSwitchEvent()) {
      uiContext.imageContext.updateImage(
          0, Arda::Gfx::displayReligions(
                 currentGenerator().ardaData.areaData.provinces));
      uiContext.imageContext.updateImage(1, Fwg::Gfx::Image());
    }
    Fwg::UI::PrerequisiteGuard guard{Fwg::PrerequisiteChecker::check(
        {Arda::PrerequisiteChecker::mappedAreas(currentGenerator())})};
    if (guard.ready()) {

      if (uiContext.triggeredDrag) {
        uiContext.triggeredDrag = false;
        uiContext.imageContext.resetTexture();
      }
    }
    ImGui::EndTabItem();
  }
}

} // namespace Arda
