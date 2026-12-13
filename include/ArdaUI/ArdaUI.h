#pragma once
#include "ArdaGen.h"
#include "ArdaUI/LayerVisualisation.h"
#include "UI/FwgUI.h"
#include "utils/ArdaPrerequisiteChecker.h"
#include <optional>
#include <string>
#include <vector>
namespace Arda {
class ArdaUI : public Fwg::UI::FwgUI {
  std::shared_ptr<Arda::ArdaGen> standaloneArdaGenerator;
  int selectedRegionId = -1;
  struct CultureEditorState {
    std::unordered_set<std::string> activeDatasets;
    std::vector<std::string> datasetNames;
    std::optional<std::string> sidecarPath;
    std::string status;
    std::weak_ptr<CultureGroup> cultureGroup;
    std::weak_ptr<LanguageGroup> languageGroup;
  } cultureEditor;
  bool showVisualLayerToggles(UI::VisualLayerSettings &layerVisibility);
  UI::VisualLayerSettings visualLayerInfos = UI::createVisualLayerSettings();

protected:
  void resetStrategicRegionSelection() {
    selectedStrategicRegionID = -1;
    strategicRegionBorderPaint = false;
  }
  void showCountryGenerationControls(Fwg::Cfg &cfg);
  void loadCountryInput(const std::string &path, bool textInput);
  // Called after successful and failed imports to reset selection and refresh
  // views.
  virtual void onCountryImportCompleted() {}

  bool strategicRegionBorderPaint = false;
  int selectedStrategicRegionID = -1;
  void refreshStrategicRegionVisualization();
  void stratRegionEdit();
  virtual void showCountryEditorControls() {}
  virtual void showCountryGameActions(Fwg::Cfg &) {}
  virtual void showCountryEditorContents() {}
  virtual void onCountryTabActivated() {}

  Arda::ArdaGen &currentGenerator() override;
  struct MapSelection {
    Fwg::UI::Drawing::ClickEvent click;
    std::shared_ptr<Fwg::Areas::Province> province;
    std::shared_ptr<Arda::ArdaRegion> region;
  };
  std::optional<MapSelection> consumeMapSelection();
  void resetMapSelection();
  std::string windowTitle() const override;
  std::string frameTitle() const override;
  void renderSettingsTabs(Fwg::Cfg &cfg) override;
  virtual void onCivilisationUpdated();
  void onProjectLoaded() override;
  Fwg::Gfx::Image readImportImage(const std::string &path, const Fwg::Cfg &cfg);
  void onAreaOperationCompleted() override;
  std::shared_ptr<Arda::ArdaRegion> getSelectedRegion();

public:
  int showCountryTab(Fwg::Cfg &cfg);
  int showStrategicRegionTab(Fwg::Cfg &cfg);
  ArdaUI();
  int shiny(std::shared_ptr<Arda::ArdaGen> &ardaGen);
  void overview(Fwg::Cfg &cfg);
  void showCivilizationTab(Fwg::Cfg &cfg);
  void showDevelopmentTab(Fwg::Cfg &cfg);
  void showPopulationTab(Fwg::Cfg &cfg);
  void showTopographyTab(Fwg::Cfg &cfg);
  void showLocationTab(Fwg::Cfg &cfg);
  void showNavmeshTab();
  void showCultureTab(Fwg::Cfg &cfg);
  void showReligionTab();
};
} // namespace Arda
