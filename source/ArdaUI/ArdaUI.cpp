#include "ArdaUI/ArdaUI.h"
#include <algorithm>

namespace Arda {

ArdaUI::ArdaUI() = default;

Fwg::Gfx::Image ArdaUI::readImportImage(const std::string &path,
                                        const Fwg::Cfg &cfg) {
  try {
    return Fwg::IO::Reader::readGenericImage(path, cfg.imageReadContext());
  } catch (const std::exception &error) {
    Fwg::Utils::Logging::logLine("Image import failed: ", error.what());
    return {};
  }
}

Arda::ArdaGen &ArdaUI::currentGenerator() { return *standaloneArdaGenerator; }

std::string ArdaUI::windowTitle() const { return "ArdaGen 0.12.0"; }
std::string ArdaUI::frameTitle() const { return "ArdaGen"; }

void ArdaUI::renderSettingsTabs(Fwg::Cfg &cfg) {
  defaultTabs(cfg, currentGenerator());
  showCivilizationTab(cfg);
  overview(cfg);
}

int ArdaUI::shiny(std::shared_ptr<Arda::ArdaGen> &ardaGen) {
  standaloneArdaGenerator = ardaGen;
  if (!standaloneArdaGenerator)
    return -1;
  resetMapSelection();
  return runApplication();
}

void ArdaUI::onCivilisationUpdated() {
  resetMapSelection();
  resetStrategicRegionSelection();
  uiContext.imageContext.resetTexture();
}

void ArdaUI::onProjectLoaded() { onCivilisationUpdated(); }

void ArdaUI::onAreaOperationCompleted() { onCivilisationUpdated(); }

void ArdaUI::overview(Fwg::Cfg &cfg) {
  if (Fwg::UI::Elements::BeginMainTabItem("Overview")) {
    if (uiContext.tabSwitchEvent()) {
      uiContext.imageContext.updateImage(
          0, currentGenerator().hasWorldImageData(cfg)
                 ? Fwg::Gfx::displayWorldCivilisationMap(
                       currentGenerator().climateData,
                       currentGenerator().provinceMap,
                       Arda::Gfx::displayWorldMap(currentGenerator(), cfg),
                       currentGenerator().regionMap, "",
                       cfg.visualizationContext())
                 : Fwg::Gfx::Image{});
      uiContext.imageContext.updateImage(1, Fwg::Gfx::Image());
    }

    ImGui::SeparatorText("Visual Layer Selection");
    ImGui::TextWrapped(
        "Toggle layers and adjust their weights to create custom "
        "visualizations.");
    ImGui::Spacing();

    if (showVisualLayerToggles(visualLayerInfos)) {
      if (Fwg::Gfx::isCurrentVisualizationDimensions(cfg.width, cfg.height,
                                                     cfg.processingArea)) {
        uiContext.imageContext.updateImage(
            0, UI::renderVisualLayers(
                   currentGenerator(), cfg.width, cfg.height, cfg,
                   currentGenerator().areaGenerationContext(cfg),
                   visualLayerInfos));
      } else {
        Fwg::Utils::Logging::logLine(
            "Skipping overview visualization: map dimensions are stale");
        uiContext.imageContext.updateImage(0, Fwg::Gfx::Image());
      }
    }

    ImGui::EndTabItem();
  }
}

bool ArdaUI::showVisualLayerToggles(UI::VisualLayerSettings &layerVisibility) {
  bool changed = false;
  for (auto &[type, info] : layerVisibility) {
    const auto label = info.composition == UI::VisualLayerComposition::Overwrite
                           ? info.name + " (Overlay)"
                           : info.name;
    if (ImGui::Checkbox(label.c_str(), &info.toggled)) {
      changed = true;
    }
    if (info.toggled && info.composition == UI::VisualLayerComposition::Blend &&
        ImGui::SliderFloat(("Weight##" + info.name).c_str(), &info.weight, 0.0f,
                           1.0f)) {
      changed = true;
    }
  }
  return changed;
}

std::optional<ArdaUI::MapSelection> ArdaUI::consumeMapSelection() {
  auto &events = uiContext.drawContext.clickEvents;
  if (uiContext.asyncContext.busy() || events.empty())
    return std::nullopt;

  const auto click = events.front();
  events.pop();
  auto &generator = currentGenerator();
  if (click.pixel < 0 ||
      static_cast<std::size_t>(click.pixel) >= generator.provinceMap.size() ||
      static_cast<std::size_t>(click.pixel) >=
          generator.provinceMap.imageData.size())
    return std::nullopt;

  const auto &colour = generator.provinceMap[click.pixel];
  if (!generator.areaData.provinceColourMap.contains(colour))
    return std::nullopt;
  const auto &province = generator.areaData.provinceColourMap.at(colour);
  if (!province)
    return std::nullopt;

  const auto region = std::ranges::find_if(
      generator.ardaData.areaData.regions, [&province](const auto &candidate) {
        return candidate && province->regionID >= 0 &&
               candidate->ID == province->regionID;
      });
  return MapSelection{
      click, province,
      region == generator.ardaData.areaData.regions.end() ? nullptr : *region};
}

void ArdaUI::resetMapSelection() {
  selectedRegionId = -1;
  cultureEditor.cultureGroup.reset();
  cultureEditor.languageGroup.reset();
  cultureEditor.activeDatasets.clear();
  cultureEditor.datasetNames.clear();
  cultureEditor.status.clear();
  uiContext.drawContext.clickEvents = {};
}

std::shared_ptr<Arda::ArdaRegion> ArdaUI::getSelectedRegion() {
  if (uiContext.asyncContext.busy())
    return nullptr;

  if (const auto selection = consumeMapSelection();
      selection && selection->region) {
    selectedRegionId = selection->region->ID;
  }

  const auto &regions = currentGenerator().ardaData.areaData.regions;
  auto selected = std::ranges::find_if(regions, [this](const auto &region) {
    return region && region->ID == selectedRegionId;
  });
  if (selected == regions.end()) {
    selected = std::ranges::find_if(
        regions, [](const auto &region) { return region != nullptr; });
    selectedRegionId = selected == regions.end() ? -1 : (*selected)->ID;
  }
  return selected == regions.end() ? nullptr : *selected;
}

} // namespace Arda
