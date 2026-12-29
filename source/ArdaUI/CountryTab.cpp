#include "ArdaUI/ArdaUI.h"
#include <misc/cpp/imgui_stdlib.h>

namespace Arda {

int ArdaUI::showCountryTab(Fwg::Cfg &cfg) {
  if (Fwg::UI::Elements::BeginMainTabItem("Countries")) {
    if (uiContext.tabSwitchEvent(true)) {
      onCountryTabActivated();
    }

    uiContext.helpContext.showHelpTextBox("Countries");
    ImGui::Text(
        "Use auto generated country map or drop it in. You may also first "
        "generate a country map, then edit it in the Maps folder, and then "
        "drop it in again.");
    ImGui::Text("You can also drag in a list of countries (in a .txt file) "
                "with the following format: #r;g;b;tag;name;adjective. See "
                "inputs/countryMappings.txt as an example. If no file is "
                "dragged in, this example file is used.");
    showCountryEditorControls();
    ImGui::PushItemWidth(scaled(150.0f));
    {
      Fwg::UI::Elements::GridLayout grid(2, scaled(150.0f), scaled(8.0f),
                                         scaled(150.0f));
      grid.AddInputInt("Number of countries",
                       &currentGenerator().ardaConfig.numCountries);
    }
    Fwg::UI::Areas::areaInputSelector(cfg);

    Fwg::UI::PrerequisiteGuard guard{
        Arda::PrerequisiteChecker::canLoadCountries(currentGenerator())};

    if (guard.ready()) {
      auto exportLocation = Fwg::Cfg::Values().mapsPath + "areas/";
      if (ImGui::Button(("Export current state of countries and states to " +
                         exportLocation)
                            .c_str())) {
        Arda::Countries::saveCountries(currentGenerator().ardaData.countries,
                                       exportLocation);
        Arda::Areas::saveRegions(
            currentGenerator().ardaData.areaData.regions, exportLocation,
            Arda::Gfx::visualiseRegions(
                currentGenerator().ardaData.areaData.regions));
      }
      showCountryGameActions(cfg);
      const auto &countries = currentGenerator().ardaData.countries;
      const auto &formables =
          currentGenerator().ardaData.simulationExport.formables;
      size_t onMapCountries = 0;
      size_t formableCountries = 0;
      for (const auto &[tag, country] : countries) {
        if (!country)
          continue;
        if (!country->ownedRegions.empty())
          ++onMapCountries;
        else if (formables.contains(country->polityID))
          ++formableCountries;
      }
      ImGui::Text("Countries on map: %zu | Total generated: %zu",
                  onMapCountries, countries.size());
      ImGui::Text("Formable countries (off map): %zu", formableCountries);
      showCountryEditorContents();
    }

    ImGui::EndTabItem();
    ImGui::PopItemWidth();
  }
  return 0;
}

void ArdaUI::showCountryGenerationControls(Fwg::Cfg &cfg) {
  auto *generator = &currentGenerator();
  {
    Fwg::UI::PrerequisiteGuard generationGuard{
        Arda::PrerequisiteChecker::canGenerateCountries(*generator)};
    if (ImGui::Button("Randomly distribute countries")) {
      cfg.randomSeed = true;
      cfg.reRandomize();
      uiContext.asyncContext.runAsync([generator]() {
        generator->generateCountries(generator->ardaFactories.countryFactory);
        return true;
      });
    }
  }
  ImGui::SameLine();
  if (generator->civilisationGenerationMode ==
      ArdaGen::CivilisationGenerationMode::Simulation) {
    Fwg::UI::PrerequisiteGuard derivationGuard{
        generator->countryDerivationPrerequisites()};
    if (ImGui::Button("Derive countries from simulation")) {
      cfg.randomSeed = true;
      cfg.reRandomize();
      uiContext.asyncContext.runAsync([generator]() {
        generator->deriveCountriesFromSimulation();

        return true;
      });
    }
  }
  ImGui::SameLine();
}
void ArdaUI::loadCountryInput(const std::string &path, bool textInput) {
  auto &cfg = Fwg::Cfg::Values();
  if (textInput) {
    auto *generator = &currentGenerator();

    uiContext.asyncContext.runAsync(
        [generator, path]() {
          generator->loadCountries(generator->ardaFactories.countryFactory,
                                   path);
          return true;
        },
        [this](Fwg::UI::TaskResult::Outcome) { onCountryImportCompleted(); });

  } else {
    auto *generator = &currentGenerator();

    uiContext.asyncContext.runAsync(
        [&cfg, generator, path, mode = cfg.areaConfig.common.inputMode]() {
          return generator->loadCountries(
              generator->ardaFactories.countryFactory, cfg, path, mode);
        },
        [this](Fwg::UI::TaskResult::Outcome) { onCountryImportCompleted(); });
  }
}
} // namespace Arda
