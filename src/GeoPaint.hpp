/* -*- Mode: c++; c-basic-offset: 4; tab-width: 4; coding: utf-8; -*-  */
/*
 * Copyright (C) 2026 RPf
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#pragma once


#include <gtkmm.h>
#include <GeoJson2.hpp>
#include <WebMapService.hpp>
#include <memory>
#include <WeatherConfigGrid.hpp>
#include <Flights.hpp>
#include <genericimg_config.h>

#include "GeoConversion.hpp"
#include "GeoBitmap.hpp"
#include "BackPaint.hpp"
#include "Math.hpp"
#include "GenericGeo.hpp"

class StarWin;

class SqlProperties
: public psc::geo::Properties
{
public:
    SqlProperties(const std::string& name, int32_t population, const std::string& region) {
        m_properties.insert(std::pair("name", std::make_unique<psc::geo::PropValueString>(name)));
        m_properties.insert(std::pair("population",  std::make_unique<psc::geo::PropValueInt>(population)));
        m_properties.insert(std::pair("region", std::make_unique<psc::geo::PropValueString>(region)));
    }
    explicit SqlProperties(const SqlProperties& other) = delete;
    virtual ~SqlProperties() = default;
};
using PtrGenProperties = std::shared_ptr<SqlProperties>;

class SqlPoint
: public psc::geo::Point
{
public:
    SqlPoint(const GeoCoordinate& coord) {
        m_coord = coord;
    }
    explicit SqlPoint(const SqlPoint& other) = delete;
    virtual ~SqlPoint() = default;

};
using PtrGenPoint = std::shared_ptr<SqlPoint>;

class SqlFeature
: public psc::geo::Feature
{
public:
    SqlFeature(const PtrGenProperties& prop, const PtrGenPoint& pnt)
    : m_geometry{pnt}
    , m_properties{prop}
    {
    }
    explicit SqlFeature(const SqlFeature& other) = delete;
    virtual ~SqlFeature() = default;

    psc::geo::PtrProperties getProperties() override {
        return m_properties;
    }
    psc::geo::PtrGeometry getGeometry() override {
        return m_geometry;
    }
protected:
    psc::geo::PtrGeometry m_geometry;
    psc::geo::PtrProperties m_properties;
};

class GeoPaint
: public BackPaint
, public WeatherConsumer
, public BaseConfigListener
, public FlightsConsumer {
public:
    GeoPaint(StarWin* starWin);
    explicit GeoPaint(const GeoPaint& other) = delete;
    virtual ~GeoPaint() = default;

    bool setGeoJsonFile(const std::string& geoJson);
    bool setImage(const std::string& image);
    void weather_image_notify(WeatherImageRequest& request) override;
    int get_weather_image_size() override;
    void drawImage(Cairo::RefPtr<Cairo::Context>&, const Glib::DateTime&, GeoPosition&, Layout&) override;
    static constexpr auto GROUP_GEO{"geo"};
    static constexpr auto KEY_GEOJSON{"geoJson"};
    static constexpr auto KEY_GEOPOINTS{"geoPoints"};
    static constexpr auto KEY_GEOMINPOPULATION{"geoMinPopulation"};
    static constexpr auto KEY_IMAGE{"image"};
    static constexpr auto DEFAULT_IMAGE{"2k_earth_daymap.jpg"};
    static constexpr auto SRC_DIR{"src"};
    static constexpr auto KEY_GEO_MARGIN{"geoMargin"};
    static constexpr auto KEY_SEARCH_FIELDS{"searchFields"};
    static constexpr auto KEY_DAYSTART{"dayStart"};
    static constexpr auto KEY_DAYEND{"dayEnd"};
    static constexpr auto GROUP_FLIGHTS{"flights"};
    static constexpr auto KEY_FLIGHT_SERVICE{"service"};
    static constexpr auto KEY_FLIGHT_REFRESH{"refresh"};
    static constexpr auto KEY_FLIGHT_LONGITUDE{"longitude"};
    static constexpr auto KEY_FLIGHT_LATITUDE{"latitude"};
    static constexpr auto KEY_FLIGHT_BOUNDS{"bounds"};

    std::string findFile(const std::string& name) override;
    std::shared_ptr<WeatherConfig> get_config() override;
    void weather_transparency_changed(Gtk::Scale *scale) override;
    std::shared_ptr<Weather> get_weather() override;
    std::shared_ptr<Weather> refresh_weather_service() override;
    void closeConfigDlg() override;
    void save_config() override;
    void on_action_preferences() override;
    void refresh();
    void setGeoMargin(double geoMargin);
    void update(const std::vector<PtrFlight>& flights) override;
    void notifyError(const Glib::ustring& error, int status) override;

    // since we do no conversions at the moment use fixed reference system
    static constexpr auto COORD_REF{CoordRefSystem(CoordRefSystem::Value::EPSG_4326)};
    static constexpr auto USEC_MIN_INTERVAL{ 60l * G_USEC_PER_SEC};
    void refresh_flight_service(bool force);
    std::shared_ptr<Flights> getFlightService();
    void updateFlights();
    bool setGeoPointsFile(const std::string& geoPointsFile);
    Gdk::RGBA heightToColor(double height_m);
    void resetFeatures(bool refresh = false);
    void setFeature(const Glib::ustring& feature);
    inline static auto MIN_COORD_DIFF{0.001};
protected:
    bool findGeoMinMax(bool addBorder = true);
    bool isEmpty(const GeoCoordinate& coord);
    Glib::ustring getName(psc::geo::PtrFeature& feat);
    void findGeoMinMax(const psc::geo::PtrGeometry& geom, GeoCoordinate& min, GeoCoordinate& max);
    void request_weather_product();
    void drawGeoImage(
         Cairo::RefPtr<Cairo::Context>& ctx
         , GeoCoordinate& diff
         , int width, int height);
    void drawWeather(
        Cairo::RefPtr<Cairo::Context>& ctx
        , int width, int height);
    void drawFeatures(
           std::vector<psc::geo::PtrFeature>& features
         , Cairo::RefPtr<Cairo::Context>& ctx
         , double fact);
    void drawGeometry(
           const psc::geo::PtrGeometry& geom
         , const psc::geo::PtrFeature& feature
         , Cairo::RefPtr<Cairo::Context>& ctx
         , double fact);
    double heightToPixel(double height_m);
    double speedToPixel(double speed);
    Gdk::RGBA gradient(double ratio);
#   ifdef USE_SQLITE3
    std::vector<psc::geo::PtrFeature> readSqlite(const std::string& sqlite);
#   endif

    void drawFlights(
        Cairo::RefPtr<Cairo::Context>& ctx
        , double fact
        , double viewSize);
    std::vector<psc::geo::PtrFeature> loadGeoFile(
        const std::string& geoPointsFile
        , const std::string&);
    double m2feet(double m);

    static constexpr auto FLIGHT_UPPER_LIMIT_M{12000.0};
    static constexpr auto LEGEND_SEGMENT_WIDTH{2};
    static constexpr auto LEGEND_HEIGHT{10};
    static constexpr auto PLACE_NAME_RED{0.1}; // also used 4 flight legend
    static constexpr auto PLACE_NAME_GREEN{0.1};
    static constexpr auto PLACE_NAME_BLUE{0.1};
    static constexpr auto FLIGHT_SHOW_LEGEND{true};
    static constexpr auto FLIGHT_LINE_WIDTH{0.8};
    static constexpr auto GEO_POINT_MARK_SIZE{3};
    static constexpr auto GEO_SHAPE_RED{0.7}; // also used 4 flight legend
    static constexpr auto GEO_SHAPE_GREEN{0.7};
    static constexpr auto GEO_SHAPE_BLUE{0.7};
    static constexpr auto GEO_SHAPE_LINE_WIDTH{0.6};
private:
    GeoBounds m_bounds;
    std::shared_ptr<GeoBitmap> m_imagePix;
    std::shared_ptr<GeoConversion> m_geoConversion;
    std::shared_ptr<GeoBitmap> m_weatherPix;
    std::shared_ptr<Weather> m_weatherService;
    bool m_weatherRequested{};
    double m_weatherTransparence;
    std::unique_ptr<ImageAsyncReaderRegistry> m_readerRegistry;
    std::shared_ptr<Flights> m_flightService;
    std::vector<PtrFlight> m_flights;
    std::vector<psc::geo::PtrFeature> m_geoVectors;
    std::vector<psc::geo::PtrFeature> m_geoPoints;
    inline static LinGradientT<double, 0.0, 1.0, 0.5, 0.0, 1.0, 0.5> gradientRed;
    inline static LinGradientT<double, 0.25, 1.0, 0.75, 0.0> gradientGreen;
    inline static LinGradientT<double, 0.25, 0.0, 0.75, 1.0> gradientBlue;
    // requires member init
    //, gradientRed{LinGradientP({0.0, 1.0, 0.5, 0.0, 1.0, 0.5})}
    //, gradientGreen{LinGradientP({0.25, 1.0, 0.75, 0.0})}
    //, gradientBlue{LinGradientP({0.25, 0.0, 0.75, 1.0})}
    //LinGradientP<double,6> gradientRed;
    //LinGradientP<double,4> gradientGreen;
    //LinGradientP<double,4> gradientBlue;
};
