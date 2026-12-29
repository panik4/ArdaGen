#include "ArdaUI/LayerVisualisation.h"
#include "civilisation/Topography.h"

namespace Arda::UI {

VisualLayerSettings createVisualLayerSettings() {
  VisualLayerSettings settings;
  const auto add = [&settings](VisualLayerType type, const char *name,
                               VisualLayerComposition composition =
                                   VisualLayerComposition::Blend) {
    settings.emplace(type,
                     VisualLayerInfo(type, false, 1.0f, name, composition));
  };

  add(VisualLayerType::HEIGHTMAP, "Heightmap");
  add(VisualLayerType::LANDFORMS, "Elevation Types");
  add(VisualLayerType::TOPOGRAPHY, "Topography");
  add(VisualLayerType::NORMALMAP, "Normal Map");
  add(VisualLayerType::INCLINATION, "Inclination");
  add(VisualLayerType::RELSURROUNDINGS, "Relative Surroundings");
  add(VisualLayerType::HUMIDITY, "Annual precipitation (mm/year)");
  add(VisualLayerType::TEMPERATURE, "Temperature");
  add(VisualLayerType::CLIMATE, "Climate");
  add(VisualLayerType::TREECLIMATE, "Tree Climate");
  add(VisualLayerType::TREEDENSITY, "Tree Density");
  add(VisualLayerType::VEGETATION, "Vegetation Structure");
  add(VisualLayerType::HABITABILITY, "Habitability");
  add(VisualLayerType::ARABLELAND, "Arable Land");
  add(VisualLayerType::SUPERSEGMENTS, "Supersegments");
  add(VisualLayerType::SEGMENTS, "Segments");
  add(VisualLayerType::PROVINCES, "Provinces");
  add(VisualLayerType::REGIONS, "Regions");
  add(VisualLayerType::PROVINCE_BORDERS, "Province Borders",
      VisualLayerComposition::Overwrite);
  add(VisualLayerType::REGION_BORDERS, "Region Borders",
      VisualLayerComposition::Overwrite);
  add(VisualLayerType::SUPERREGIONS, "Superregions");
  add(VisualLayerType::CONTINENTS, "Continents");
  add(VisualLayerType::POPULATION, "Population");
  add(VisualLayerType::DEVELOPMENT, "Development");
  add(VisualLayerType::LOCATIONS, "Locations");
  add(VisualLayerType::WORLD_MAP, "World Map");
  add(VisualLayerType::CIVILISATION_MAP, "Civilisation Map");
  add(VisualLayerType::COUNTRIES, "Countries");
  add(VisualLayerType::CULTUREGROUPS, "Culture Groups");
  add(VisualLayerType::CULTURES, "Cultures");
  add(VisualLayerType::RELIGIONS, "Religions");
  return settings;
}

VisualLayerSettings createVisualLayerPreset(const VisualLayerPreset preset) {
  auto settings = createVisualLayerSettings();
  const auto enable = [&settings](const VisualLayerType type,
                                  const float weight = 1.0f) {
    auto &layer = settings.at(type);
    layer.toggled = true;
    layer.weight = weight;
  };

  switch (preset) {
  case VisualLayerPreset::Countries:
    enable(VisualLayerType::COUNTRIES);
    enable(VisualLayerType::REGION_BORDERS);
    break;
  case VisualLayerPreset::States:
    enable(VisualLayerType::COUNTRIES);
    enable(VisualLayerType::PROVINCE_BORDERS);
    enable(VisualLayerType::REGION_BORDERS);
    break;
  case VisualLayerPreset::Provinces:
    enable(VisualLayerType::PROVINCES);
    enable(VisualLayerType::PROVINCE_BORDERS);
    break;
  case VisualLayerPreset::Locations:
    enable(VisualLayerType::WORLD_MAP);
    enable(VisualLayerType::LOCATIONS);
    break;
  case VisualLayerPreset::Continents:
    enable(VisualLayerType::CONTINENTS);
    enable(VisualLayerType::PROVINCE_BORDERS);
    break;
  case VisualLayerPreset::StrategicRegions:
    enable(VisualLayerType::SUPERREGIONS);
    enable(VisualLayerType::REGION_BORDERS);
    break;
  case VisualLayerPreset::Cultures:
    enable(VisualLayerType::CULTURES);
    break;
  case VisualLayerPreset::Religions:
    enable(VisualLayerType::RELIGIONS);
    break;
  case VisualLayerPreset::Localisation:
    enable(VisualLayerType::CULTUREGROUPS);
    break;
  }
  return settings;
}

Fwg::Gfx::Image
renderVisualLayers(ArdaGen &generator, const int width, const int height,
                   const Fwg::Cfg &config,
                   const Fwg::Areas::AreaGenerationContext &areaContext,
                   const VisualLayerSettings &settings,
                   const int selectedStrategicRegionID) {
  if (!Fwg::Gfx::isCurrentVisualizationDimensions(width, height,
                                                  config.processingArea) ||
      width != config.width || height != config.height ||
      areaContext.width != width || areaContext.height != height ||
      areaContext.processingArea != width * height) {
    Fwg::Utils::Logging::logLine(
        "Skipping layer visualization: invalid or stale map dimensions");
    return {};
  }
  const auto visualizationContext = config.visualizationContext();
  const auto climateContext = config.climateGenerationContext();
  const Fwg::Terrain::TerrainGenerationContext terrainContext(
      config.width, config.height, config.baseArea, config.latitudeSouthDegrees,
      config.latitudeNorthDegrees);
  std::vector<Fwg::Gfx::WeightedImage> layers;
  for (const auto &[type, info] : settings) {
    if (!info.toggled || info.composition != VisualLayerComposition::Blend) {
      continue;
    }

    switch (type) {
    case VisualLayerType::HEIGHTMAP:
      if (!generator.hasHeightmapData(config))
        return {};
      layers.push_back(
          {Fwg::Gfx::displayHeightMap(generator.terrainData.detailedHeightMap,
                                      visualizationContext),
           info.weight});
      break;
    case VisualLayerType::LANDFORMS:
      if (!generator.hasLandformsData(config))
        return {};
      layers.push_back(
          {Fwg::Gfx::landFormMap(generator.terrainData, config.terrainConfig,
                                 terrainContext),
           info.weight});
      break;
    case VisualLayerType::TOPOGRAPHY:
      if (!generator.hasAltitudeData(config))
        return {};
      layers.push_back(
          {Fwg::Gfx::topographyMap(generator.terrainData.elevationMeters, width,
                                   height),
           info.weight});
      break;
    case VisualLayerType::NORMALMAP:
      if (!generator.hasShadingData(config))
        return {};
      layers.push_back(
          {Fwg::Gfx::displaySobelMap(generator.terrainData.sobelData,
                                     visualizationContext),
           info.weight});
      break;
    case VisualLayerType::INCLINATION:
      if (!generator.hasInclinationData(config))
        return {};
      layers.push_back(
          {Fwg::Gfx::displayHeightMap(generator.terrainData.slopePercent,
                                      visualizationContext),
           info.weight});
      break;
    case VisualLayerType::RELSURROUNDINGS:
      if (!generator.hasDistanceData(config))
        return {};
      layers.push_back(
          {Fwg::Gfx::displayHeightMap(generator.terrainData.distance,
                                      visualizationContext),
           info.weight});
      break;
    case VisualLayerType::HUMIDITY:
      if (!generator.hasAnnualPrecipitationData(config))
        return {};
      layers.push_back({Fwg::Gfx::Climate::displayAnnualPrecipitation(
                            generator.climateData, climateContext),
                        info.weight});
      break;
    case VisualLayerType::TEMPERATURE:
      if (!generator.hasTemperatureData(config))
        return {};
      layers.push_back({Fwg::Gfx::Climate::displayTemperature(
                            generator.climateData, climateContext),
                        info.weight});
      break;
    case VisualLayerType::CLIMATE:
      if (!generator.hasClimateClassificationData(config))
        return {};
      layers.push_back({Fwg::Gfx::Climate::displayClimate(
                            generator.climateData, false, config.climateConfig,
                            climateContext, {}),
                        info.weight});
      break;
    case VisualLayerType::TREECLIMATE:
      if (!generator.hasClimateClassificationData(config) ||
          !generator.hasForestsData(config))
        return {};
      layers.push_back(
          {Fwg::Gfx::Climate::displayClimate(
               generator.climateData, true, config.climateConfig,
               climateContext,
               Civilization::forestCoverageMask(generator.ardaData.civLayer,
                                                config.processingArea)),
           info.weight});
      break;
    case VisualLayerType::VEGETATION: {
      if (!generator.hasForestsData(config) ||
          generator.ardaData.civLayer.effectiveCanopy.empty())
        return {};
      Fwg::Gfx::Image image(config.width, config.height, 24);
      const std::array<Fwg::Gfx::Colour, 4> colours{
          Fwg::Gfx::Colour(220, 195, 120), Fwg::Gfx::Colour(155, 185, 95),
          Fwg::Gfx::Colour(65, 130, 65), Fwg::Gfx::Colour(15, 65, 35)};
      for (int pixel = 0; pixel < config.processingArea; ++pixel)
        for (size_t structure = 0;
             structure < Civilization::vegetationTypes.size(); ++structure)
          if (generator.ardaData.civLayer.has(
                  pixel, Civilization::vegetationTypes[structure]))
            image.setColourAtIndex(pixel, colours[structure]);
      layers.push_back({std::move(image), info.weight});
      break;
    }
    case VisualLayerType::TREEDENSITY:
      if (!generator.hasForestsData(config))
        return {};
      layers.push_back(
          {Fwg::Gfx::Climate::displayCanopyCoverage(
               generator.ardaData.civLayer.effectiveCanopy, climateContext),
           info.weight});
      break;
    case VisualLayerType::HABITABILITY:
      if (!generator.hasHabitabilityData(config))
        return {};
      layers.push_back(
          {Fwg::Gfx::displayHabitability(generator.climateData.habitabilities,
                                         climateContext),
           info.weight});
      break;
    case VisualLayerType::ARABLELAND:
      if (!generator.hasArableLandData(config))
        return {};
      layers.push_back({Fwg::Gfx::Climate::displayArableLand(
                            generator.climateData, climateContext),
                        info.weight});
      break;
    case VisualLayerType::SUPERSEGMENTS:
      if (!generator.hasSuperSegmentsData(config))
        return {};
      layers.push_back({Fwg::Gfx::Segments::displaySuperSegments(
                            generator.areaData.superSegments, areaContext),
                        info.weight});
      break;
    case VisualLayerType::SEGMENTS:
      if (!generator.hasSegmentsData(config))
        return {};
      layers.push_back({Fwg::Gfx::Segments::displaySegments(
                            generator.areaData.segments, areaContext),
                        info.weight});
      break;
    case VisualLayerType::PROVINCES:
      if (!generator.hasProvinceImageData(config))
        return {};
      layers.push_back({generator.provinceMap, info.weight});
      break;
    case VisualLayerType::REGIONS:
      if (!generator.hasRegionImageData(config))
        return {};
      layers.push_back({generator.regionMap, info.weight});
      break;
    case VisualLayerType::PROVINCE_BORDERS:
    case VisualLayerType::REGION_BORDERS:
      break;
    case VisualLayerType::SUPERREGIONS:
      layers.push_back({Arda::Gfx::visualiseStrategicRegions(
                            generator.superRegionMap,
                            generator.ardaData.areaData.superRegions,
                            selectedStrategicRegionID),
                        info.weight});
      break;
    case VisualLayerType::CONTINENTS:
      if (!generator.hasContinentsData(config))
        return {};
      layers.push_back({Fwg::Gfx::simpleContinents(
                            generator.areaData.continents,
                            generator.areaData.seaBodies, areaContext),
                        info.weight});
      break;
    case VisualLayerType::POPULATION:
      if (!generator.hasPopulationData())
        return {};
      layers.push_back(
          {Arda::Gfx::displayPopulation(generator.ardaData.areaData.provinces),
           info.weight});
      break;
    case VisualLayerType::DEVELOPMENT:
      if (!generator.hasDevelopmentData())
        return {};
      layers.push_back(
          {Arda::Gfx::displayDevelopment(generator.ardaData.areaData.provinces),
           info.weight});
      break;
    case VisualLayerType::LOCATIONS:
      if (!generator.hasLocationData() || !generator.hasWorldImageData(config))
        return {};
      layers.push_back({Arda::Gfx::displayLocations(
                            generator.areaData.regions,
                            Arda::Gfx::displayWorldMap(generator, config)),
                        info.weight});
      break;
    case VisualLayerType::WORLD_MAP:
      if (!generator.hasWorldImageData(config))
        return {};
      layers.push_back(
          {Arda::Gfx::displayWorldMap(generator, config), info.weight});
      break;
    case VisualLayerType::CIVILISATION_MAP:
      if (!generator.hasWorldImageData(config))
        return {};
      layers.push_back({Fwg::Gfx::displayWorldCivilisationMap(
                            generator.climateData, generator.provinceMap,
                            Arda::Gfx::displayWorldMap(generator, config),
                            generator.regionMap, "", visualizationContext),
                        info.weight});
      break;
    case VisualLayerType::COUNTRIES:
      if ((generator.countryMap.width() != width ||
           generator.countryMap.height() != height ||
           generator.countryMap.size() != config.processingArea) &&
          generator.worldMap.width() == width &&
          generator.worldMap.height() == height &&
          generator.hasWorldImageData(config)) {
        generator.visualiseCountries(generator.countryMap, generator.worldMap);
      }
      layers.push_back({generator.countryMap, info.weight});
      break;
    case VisualLayerType::CULTUREGROUPS:
      if (!generator.hasCultureData())
        return {};
      layers.push_back({Arda::Gfx::displayCultureGroups(
                            generator.ardaData.areaData.provinces),
                        info.weight});
      break;
    case VisualLayerType::CULTURES:
      if (!generator.hasCultureData())
        return {};
      layers.push_back(
          {Arda::Gfx::displayCultures(generator.ardaData.areaData.provinces),
           info.weight});
      break;
    case VisualLayerType::RELIGIONS:
      if (!generator.hasCultureData())
        return {};
      layers.push_back(
          {Arda::Gfx::displayReligions(generator.ardaData.areaData.provinces),
           info.weight});
      break;
    }
  }
  auto composedImage = Fwg::Gfx::mergeWeightedImages(width, height, layers);
  if (!layers.empty() && composedImage.size() == 0)
    return {};
  for (const auto &[type, info] : settings) {
    if (!info.toggled ||
        info.composition != VisualLayerComposition::Overwrite) {
      continue;
    }

    switch (type) {
    case VisualLayerType::PROVINCE_BORDERS:
      if (!Fwg::Gfx::applyAreaBorders(composedImage,
                                      generator.areaData.provinces)) {
        Fwg::Utils::Logging::logLine("Skipping layer visualization: province "
                                     "borders do not match map dimensions");
        return {};
      }
      break;
    case VisualLayerType::REGION_BORDERS:
      if (!Fwg::Gfx::applyAreaBorders(composedImage,
                                      generator.ardaData.areaData.regions)) {
        Fwg::Utils::Logging::logLine("Skipping layer visualization: region "
                                     "borders do not match map dimensions");
        return {};
      }
      break;
    default:
      break;
    }
  }
  return composedImage;
}

} // namespace Arda::UI
