#include "ArdaUI/ArdaUI.h"
#include <misc/cpp/imgui_stdlib.h>

namespace Arda {

void ArdaUI::showCivilizationTab(Fwg::Cfg &cfg) {
  if (Fwg::UI::Elements::BeginMainTabItem(
          "Civilisation", !currentGenerator().hasCivilisationData())) {
    if (uiContext.tabSwitchEvent()) {
      uiContext.imageContext.resetTexture();
    }
    uiContext.helpContext.showHelpTextBox("Civilisation");

    ImGui::SeparatorText("Civilisation Parameters");
    auto &mode = currentGenerator().civilisationGenerationMode;
    ImGui::TextUnformatted("Automatic generation mode");
    if (ImGui::RadioButton("Direct (non-simulation)",
                           mode == ArdaGen::CivilisationGenerationMode::Direct))
      mode = ArdaGen::CivilisationGenerationMode::Direct;
    ImGui::SameLine();
    if (ImGui::RadioButton(
            "Simulation",
            mode == ArdaGen::CivilisationGenerationMode::Simulation)) {
      mode = ArdaGen::CivilisationGenerationMode::Simulation;
    }

    {
      Fwg::UI::Elements::GridLayout grid(2, scaled(250.0f), scaled(12.0f));

      auto &civilizationConfig =
          currentGenerator().ardaConfig.civilizationConfig;
      grid.AddInputDouble("Development Influence",
                          &civilizationConfig.developmentInfluence, 0.0, 10.0);
      grid.AddInputDouble("Min Development",
                          &civilizationConfig.minimumDevelopment, 0.0, 10.0);
      grid.AddInputDouble("Max Development",
                          &civilizationConfig.maximumDevelopment, 0.0, 10.0);
      grid.AddInputDouble(
          "Urban Factor",
          &currentGenerator().ardaConfig.locationConfig.urbanFactor, 0.0, 10.0);
      grid.AddInputDouble(
          "Agriculture Factor",
          &currentGenerator().ardaConfig.locationConfig.agricultureFactor, 0.0,
          10.0);
    }

    ImGui::Spacing();

    // scoping the guard to ensure only the button is disabled, not the whole
    // tab, so the user can still edit parameters and go through tabs
    {
      Fwg::UI::PrerequisiteGuard guard{
          Arda::PrerequisiteChecker::canGenerateCivilisation(currentGenerator(),
                                                             cfg)};
      if (guard.ready()) {
        if (Fwg::UI::Elements::AutomationStepButton(
                "Generate all civilisation data automatically")) {
          uiContext.asyncContext.runAsync(
              [this, mode]() {
                return currentGenerator().genCivilisationData(mode);
              },
              [this](Fwg::UI::TaskResult::Outcome) {
                onCivilisationUpdated();
              });
        }
      }
    }

    ImGui::Spacing();
    ImGui::SeparatorText("Manually edit civ data");

    if (Fwg::UI::Elements::BeginSubTabBar("Civilisation stuff")) {
      showTopographyTab(cfg);
      showDevelopmentTab(cfg);
      showPopulationTab(cfg);
      showCultureTab(cfg);
      showLocationTab(cfg);

      Fwg::UI::Elements::EndSubTabBar();
    }
    ImGui::EndTabItem();
  }
}

void ArdaUI::showDevelopmentTab(Fwg::Cfg &cfg) {
  if (Fwg::UI::Elements::BeginSubTabItem(
          "Development", !currentGenerator().hasDevelopmentData())) {
    uiContext.helpContext.showHelpTextBox("Development");
    if (uiContext.tabSwitchEvent(true)) {
      uiContext.imageContext.updateImage(
          0, currentGenerator().hasDevelopmentData()
                 ? Arda::Gfx::displayDevelopment(
                       currentGenerator().ardaData.areaData.provinces)
                 : Fwg::Gfx::Image{});
      uiContext.imageContext.updateImage(
          1, currentGenerator().hasWorldImageData(cfg)
                 ? Arda::Gfx::displayWorldMap(currentGenerator(), cfg)
                 : Fwg::Gfx::Image{});
    }
    Fwg::UI::PrerequisiteGuard guard{
        Arda::PrerequisiteChecker::canLoadDevelopment(currentGenerator())};
    if (guard.ready()) {
      if (uiContext.triggeredDrag) {
        uiContext.triggeredDrag = false;
        currentGenerator().loadDevelopment(
            cfg, readImportImage(uiContext.draggedFile, cfg));
        uiContext.imageContext.resetTexture();
      }

      ImGui::SeparatorText("Continent Development Modifiers");
      ImGui::TextWrapped("Base development affects the overall level of "
                         "development on a continent. It is still dependent on "
                         "climate and habitability.");

      {
        Fwg::UI::Elements::GridLayout grid(2, scaled(250.0f), scaled(12.0f));

        for (auto &continent :
             currentGenerator().ardaData.areaData.continents) {
          std::string label = "Continent " + std::to_string(continent->ID);
          grid.AddInputDouble(label.c_str(), &continent->developmentModifier,
                              0.0, 10.0);
        }
      }

      ImGui::Spacing();

      {
        Fwg::UI::PrerequisiteGuard generationGuard{
            Arda::PrerequisiteChecker::canGenerateDevelopment(
                currentGenerator(), cfg)};
        if (Fwg::UI::Elements::Button("Generate with Random Modifiers", false,
                                      ImVec2(250, 0))) {
          currentGenerator().ardaConfig.civilizationConfig.randomDevelopment =
              true;
          uiContext.asyncContext.runAsync([&cfg, this]() {
            return currentGenerator().genDevelopment(cfg);
          });
        }

        ImGui::SameLine();

        if (Fwg::UI::Elements::ImportantStepButton(
                "Generate with Current Modifiers", ImVec2(250, 0))) {
          uiContext.asyncContext.runAsync([&cfg, this]() {
            currentGenerator().ardaConfig.civilizationConfig.randomDevelopment =
                false;
            return currentGenerator().genDevelopment(cfg);
          });
        }

        ImGui::Spacing();
        ImGui::SeparatorText("Edit Selected Continent");

        // get the clicked state
        auto modifiableState = getSelectedRegion();
        if (modifiableState != nullptr && modifiableState->continentID >= 0 &&
            modifiableState->continentID <
                currentGenerator().ardaData.areaData.continents.size()) {
          ImGui::TextWrapped(
              "Click a continent in the image and then modify the "
              "base development modifiers.");

          auto continent =
              currentGenerator()
                  .ardaData.areaData.continents[modifiableState->continentID];

          {
            Fwg::UI::Elements::GridLayout grid(2, scaled(250.0f),
                                               scaled(12.0f));

            grid.AddText("Selected Continent", "%d",
                         modifiableState->continentID);

            if (grid.AddInputDouble("Development Modifier",
                                    &continent->developmentModifier, 0.0,
                                    10.0)) {
              uiContext.asyncContext.runAsync([&cfg, this]() {
                currentGenerator()
                    .ardaConfig.civilizationConfig.randomDevelopment = false;
                return currentGenerator().genDevelopment(cfg);
              });
            }
          }
        } else {
          ImGui::TextColored(
              ImVec4(0.8f, 0.8f, 0.2f, 1.0f),
              "No continent selected. Click on a continent to select it.");
        }
      }
    }
    ImGui::EndTabItem();
  }
}

void ArdaUI::showPopulationTab(Fwg::Cfg &cfg) {
  if (Fwg::UI::Elements::BeginSubTabItem(
          "Population", !currentGenerator().hasPopulationData())) {
    uiContext.helpContext.showHelpTextBox("Population");
    if (uiContext.tabSwitchEvent()) {
      uiContext.imageContext.updateImage(
          0, currentGenerator().hasPopulationData()
                 ? Arda::Gfx::displayPopulation(
                       currentGenerator().ardaData.areaData.provinces)
                 : Fwg::Gfx::Image{});
      uiContext.imageContext.updateImage(
          1, currentGenerator().hasWorldImageData(cfg)
                 ? Arda::Gfx::displayWorldMap(currentGenerator(), cfg)
                 : Fwg::Gfx::Image{});
    }

    ImGui::SeparatorText("Population Configuration");

    {
      Fwg::UI::Elements::GridLayout grid(2, scaled(250.0f), scaled(12.0f));

      if (grid.AddInputDouble(
              "World Population Factor",
              &currentGenerator().ardaConfig.worldPopulationFactor, 0.0,
              10.0)) {
        currentGenerator().ardaConfig.calculateTargetWorldPopulation();
      }

      grid.AddText("Target Population", "%.1f Mio",
                   currentGenerator().ardaConfig.targetWorldPopulation /
                       1000'000.0);

      grid.AddText("Current Population", "%.1f Mio",
                   currentGenerator().ardaStats.totalWorldPopulation /
                       1000'000.0);
    }

    ImGui::Spacing();

    Fwg::UI::PrerequisiteGuard guard{
        Arda::PrerequisiteChecker::canLoadPopulation(currentGenerator())};
    if (guard.ready()) {
      {
        Fwg::UI::PrerequisiteGuard populationGuard{
            Arda::PrerequisiteChecker::canGeneratePopulation(currentGenerator(),
                                                             cfg)};
        if (Fwg::UI::Elements::ImportantStepButton("Generate Population",
                                                   ImVec2(220, 0))) {
          uiContext.asyncContext.runAsync(
              [this]() { return currentGenerator().genPopulation(); });
        }
      }

      ImGui::Spacing();
      ImGui::SeparatorText("Load Custom Population");
      ImGui::TextWrapped(
          "Drag and drop an image of the correct resolution to set "
          "population density. The red channel will be used where "
          "bright red = high population, black = no population.");

      if (uiContext.triggeredDrag) {
        uiContext.triggeredDrag = false;
        currentGenerator().loadPopulation(
            cfg, readImportImage(uiContext.draggedFile, cfg));
        uiContext.imageContext.resetTexture();
      }
    }
    ImGui::EndTabItem();
  }
}

void ArdaUI::showTopographyTab(Fwg::Cfg &cfg) {
  if (Fwg::UI::Elements::BeginSubTabItem(
          "Topography", !currentGenerator().hasNaturalFeaturesData())) {
    if (uiContext.tabSwitchEvent()) {
      uiContext.imageContext.updateImage(
          0, currentGenerator().hasNaturalFeaturesData() &&
                     currentGenerator().hasWorldImageData(cfg)
                 ? Arda::Gfx::displayTopography(
                       currentGenerator().ardaData.civLayer,
                       Arda::Gfx::displayWorldMap(currentGenerator(), cfg))
                 : Fwg::Gfx::Image{});
      uiContext.imageContext.updateImage(1, Fwg::Gfx::Image());
    }
    Fwg::UI::PrerequisiteGuard guard{
        Arda::PrerequisiteChecker::canLoadNaturalFeatures(currentGenerator())};
    if (guard.ready()) {
      ImGui::SeparatorText("Natural Features Generation");

      {
        Fwg::UI::PrerequisiteGuard generationGuard{
            Arda::PrerequisiteChecker::canGenerateNaturalFeatures(
                currentGenerator())};
        if (Fwg::UI::Elements::ImportantStepButton("Generate Natural Features",
                                                   ImVec2(220, 0))) {
          uiContext.asyncContext.runAsync(
              [this]() { return currentGenerator().genNaturalFeatures(); });
        }
      }

      ImGui::Spacing();
      ImGui::SeparatorText("Load Custom Topography");
      ImGui::TextWrapped(
          "Drag and drop an image containing marshes and wasteland. "
          "Location colours are ignored; existing locations are preserved.");
      ImGui::TextWrapped("Development and population remain unchanged.");

      if (uiContext.triggeredDrag) {
        uiContext.triggeredDrag = false;
        currentGenerator().loadNaturalFeatures(
            cfg, readImportImage(uiContext.draggedFile, cfg));
        uiContext.imageContext.resetTexture();
      }
    }
    ImGui::EndTabItem();
  }
}

void ArdaUI::showLocationTab(Fwg::Cfg &cfg) {
  if (Fwg::UI::Elements::BeginSubTabItem(
          "Locations", !currentGenerator().hasLocationData())) {
    uiContext.helpContext.showHelpTextBox("Locations");
    if (uiContext.tabSwitchEvent()) {
      uiContext.imageContext.updateImage(
          0, currentGenerator().hasLocationData() &&
                     currentGenerator().hasWorldImageData(cfg)
                 ? Arda::Gfx::displayLocations(
                       currentGenerator().areaData.regions,
                       Arda::Gfx::displayWorldMap(currentGenerator(), cfg))
                 : Fwg::Gfx::Image{});
      uiContext.imageContext.updateImage(
          1, currentGenerator().hasLocationData() &&
                     currentGenerator().hasWorldImageData(cfg)
                 ? Arda::Gfx::displayConnections(
                       currentGenerator().areaData.regions,
                       uiContext.imageContext.activeImages[0])
                 : Fwg::Gfx::Image{});
    }

    ImGui::SeparatorText("Location Configuration");

    {
      Fwg::UI::Elements::GridLayout grid(2, scaled(250.0f), scaled(12.0f));

      grid.AddSliderInt(
          "Cities Per Region",
          &currentGenerator().ardaConfig.locationConfig.citiesPerRegion, 1, 10);
      grid.AddSliderInt(
          "Agriculture Per Region",
          &currentGenerator().ardaConfig.locationConfig.agriculturePerRegion, 1,
          10);
    }

    ImGui::Spacing();

    Fwg::UI::PrerequisiteGuard guard{
        Arda::PrerequisiteChecker::canLoadLocations(currentGenerator())};

    ImGui::SeparatorText("Location Management");

    if (guard.ready()) {
      {
        Fwg::UI::PrerequisiteGuard clearGuard{
            Arda::PrerequisiteChecker::canClearLocations(currentGenerator())};
        if (Fwg::UI::Elements::Button("Clear All Locations", false,
                                      ImVec2(200, 0))) {
          uiContext.asyncContext.runAsync([this]() {
            currentGenerator().clearLocations();
            return true;
          });
        }
      }

      ImGui::SameLine();

      {
        Fwg::UI::PrerequisiteGuard generationGuard{
            Arda::PrerequisiteChecker::canGenerateLocations(currentGenerator(),
                                                            cfg)};
        if (Fwg::UI::Elements::ImportantStepButton("Generate All Locations",
                                                   ImVec2(200, 0))) {
          uiContext.asyncContext.runAsync(
              [this]() { return currentGenerator().genLocations(); });
        }
      }

      ImGui::Spacing();

      // Organized in a table
      if (ImGui::BeginTable("LocationGeneration", 1,
                            ImGuiTableFlags_SizingStretchSame)) {

        // --- GENERATION BUTTONS ---
        ImGui::TableNextColumn();
        ImGui::SeparatorText("Generate Random");
        const std::vector<
            std::pair<const char *, Fwg::Civilization::LocationType>>
            genButtons = {
                {"Generate Cities", Fwg::Civilization::LocationType::City},
                {"Generate Farms", Fwg::Civilization::LocationType::Farm},
                {"Generate Ports", Fwg::Civilization::LocationType::Port},
                {"Generate Mines", Fwg::Civilization::LocationType::Mine},
                {"Generate Forests", Fwg::Civilization::LocationType::Forest}};

        for (auto &[label, type] : genButtons) {
          Fwg::UI::PrerequisiteGuard categoryGuard{
              Arda::PrerequisiteChecker::canGenerateLocationType(
                  currentGenerator(), cfg, type)};
          if (ImGui::Button(label, ImVec2(-1, 0))) {
            uiContext.asyncContext.runAsync([this, type]() {
              return currentGenerator().genLocationType(type);
            });
          }
        }

        ImGui::EndTable();
      }

      ImGui::Spacing();
      ImGui::SeparatorText("Load Custom Locations");
      ImGui::TextWrapped("An image replaces all cities, farms, ports, mines "
                         "and forests. Natural topography is preserved.");

      if (uiContext.triggeredDrag) {
        uiContext.triggeredDrag = false;
        currentGenerator().loadLocations(
            readImportImage(uiContext.draggedFile, cfg));
        uiContext.imageContext.resetTexture();
      }
    }
    ImGui::EndTabItem();
  }
}

void ArdaUI::showNavmeshTab() {
  if (Fwg::UI::Elements::BeginSubTabItem("Navmesh")) {
    if (uiContext.tabSwitchEvent()) {
      uiContext.imageContext.updateImage(
          0, Arda::Gfx::displayConnections(currentGenerator().areaData.regions,
                                           currentGenerator().locationMap));
      uiContext.imageContext.updateImage(1, currentGenerator().regionMap);
    }

    ImGui::SeparatorText("Navmesh Generation");

    if (currentGenerator().hasRegionImageData(Fwg::Cfg::Values()) &&
        currentGenerator().locationMap.initialised()) {
      // if (ImGui::Button("Generate Navmesh")) {
      //   uiContext.asyncContext.runAsync([this]() {
      //     currentGenerator().genNavmesh({}, {});
      //     uiContext.imageContext.resetTexture();
      //     return true;
      //   });
      // }

      if (uiContext.triggeredDrag) {
        uiContext.triggeredDrag = false;
      }
    } else {
      ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f),
                         "Generate other maps first");
    }
    ImGui::EndTabItem();
  }
}

} // namespace Arda
