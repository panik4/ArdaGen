#include "ArdaUI/ArdaUI.h"
#include <misc/cpp/imgui_stdlib.h>

namespace Arda {

void ArdaUI::refreshStrategicRegionVisualization() {
  auto &config = Fwg::Cfg::Values();
  if (Fwg::Gfx::isCurrentVisualizationDimensions(config.width, config.height,
                                                 config.processingArea)) {
    uiContext.imageContext.updateImage(
        0, Arda::UI::renderVisualLayers(
               currentGenerator(), config.width, config.height, config,
               currentGenerator().areaGenerationContext(config),
               Arda::UI::createVisualLayerPreset(
                   Arda::UI::VisualLayerPreset::StrategicRegions),
               selectedStrategicRegionID));
  } else {
    Fwg::Utils::Logging::logLine(
        "Skipping strategic region visualization: map dimensions are stale");
    uiContext.imageContext.updateImage(0, Fwg::Gfx::Image());
  }
  uiContext.imageContext.updateImage(1, Fwg::Gfx::Image());
}

void ArdaUI::stratRegionEdit() {
  const auto selection = consumeMapSelection();
  if (!selection || !selection->region)
    return;

  auto &generator = currentGenerator();
  const auto &state = selection->region;
  if (state->superRegionID < 0 ||
      state->superRegionID >=
          static_cast<int>(generator.ardaData.areaData.superRegions.size()))
    return;

  const auto stratRegion =
      generator.ardaData.areaData.superRegions[state->superRegionID];
  if (!stratRegion)
    return;

  if (strategicRegionBorderPaint) {
    if (selectedStrategicRegionID < 0 ||
        selectedStrategicRegionID >=
            static_cast<int>(generator.ardaData.areaData.superRegions.size()))
      return;

    const auto rootRegion =
        generator.ardaData.areaData.superRegions[selectedStrategicRegionID];
    if (!rootRegion || rootRegion == stratRegion)
      return;

    try {
      generator.moveRegionToStrategicRegion(state, rootRegion);
      selectedStrategicRegionID = rootRegion->ID;
    } catch (const std::invalid_argument &error) {
      Fwg::Utils::Logging::logLine(error.what());
      return;
    }
  } else {
    selectedStrategicRegionID = stratRegion->ID;
  }
  refreshStrategicRegionVisualization();
}

int ArdaUI::showStrategicRegionTab(Fwg::Cfg &cfg) {
  auto *generator = &currentGenerator();
  if (Fwg::UI::Elements::BeginMainTabItem("Strategic Regions")) {
    if (uiContext.tabSwitchEvent(true)) {
      selectedStrategicRegionID = -1;
      refreshStrategicRegionVisualization();
    }
    uiContext.helpContext.showHelpTextBox("Strategic Regions");
    Fwg::UI::Areas::areaInputSelector(cfg);
    ImGui::Checkbox("Draw-borders", &strategicRegionBorderPaint);

    ImGui::Checkbox("Ignore strategic region validation failures",
                    &generator->ignoreStrategicRegionValidationFailures);
    ImGui::TextWrapped("Retains regions with unresolved centroid, "
                       "connectivity, or land/sea composition failures. "
                       "Exported maps may fail in game.");
    ImGui::SeparatorText("Strategic Region Parameters");

    {
      Fwg::UI::Elements::GridLayout grid(2, scaled(250.0f), scaled(12.0f));

      grid.AddInputFloat("Region Factor",
                         &generator->ardaConfig.superRegionFactor, 0.0f, 10.0f);
      grid.AddInputFloat("Min Distance Factor",
                         &generator->ardaConfig.superRegionMinDistanceFactor,
                         0.0f, 10.0f);
      auto &settings = generator->ardaConfig.strategicRegionSettings;
      grid.AddInputFloat("Island Area Fraction", &settings.islandAreaFraction,
                         0.0f, 10.0f);
      grid.AddInputFloat("Coastal Reach", &settings.coastalReach, 0.0f, 10.0f);
      grid.AddInputFloat("Island Gap", &settings.islandGap, 0.0f, 10.0f);
      grid.AddInputFloat("Island Group Extent", &settings.groupExtent, 0.0f,
                         10.0f);
    }

    ImGui::Spacing();
    ImGui::TextWrapped("Island area is a fraction of target land region area. "
                       "Distances use its square root. Zero distance disables "
                       "that operation; zero area promotes every island.");
    Fwg::UI::PrerequisiteGuard guard{
        Arda::PrerequisiteChecker::canGenerateStrategicRegions(
            currentGenerator())};

    if (guard.ready()) {
      {
        Fwg::UI::PrerequisiteGuard generationGuard{
            Arda::PrerequisiteChecker::canGenerateStrategicRegions(*generator)};
        if (Fwg::UI::Elements::ImportantStepButton("Generate Strategic Regions",
                                                   ImVec2(250, 0))) {
          uiContext.asyncContext.runAsync([generator]() {
            if (!generator->generateStrategicRegions(
                    generator->ardaFactories.superRegionFactory))
              return false;
            return true;
          });
        }
      }
      if (Fwg::UI::Elements::Button("Generate Template", false,
                                    ImVec2(200, 0))) {
        Arda::Gfx::generateStrategicRegionTemplate(generator->areaData.regions);
      }

      {
        Fwg::UI::PrerequisiteGuard importGuard{
            Arda::PrerequisiteChecker::canLoadStrategicRegions(*generator)};
        if (importGuard.ready() && uiContext.triggeredDrag) {
          auto selectedGenerator = generator;
          const auto draggedFile = uiContext.draggedFile;
          const auto inputMode = cfg.areaConfig.common.inputMode;
          uiContext.asyncContext.runAsync(
              [&cfg, selectedGenerator, draggedFile, inputMode]() {
                return selectedGenerator->loadStrategicRegions(
                    selectedGenerator->ardaFactories.superRegionFactory, cfg,
                    draggedFile, inputMode);
              },
              [this](Fwg::UI::TaskResult::Outcome) {
                uiContext.triggeredDrag = false;
                resetStrategicRegionSelection();
                refreshStrategicRegionVisualization();
              });
        }
      }
      stratRegionEdit();
    }
    ImGui::EndTabItem();
  }
  return 0;
}

} // namespace Arda
