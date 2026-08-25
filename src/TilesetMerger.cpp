#include "TilesetMerger.h"
#include "B3DMWriter.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

// --------------------------------------------------
// WGS84
// --------------------------------------------------

static constexpr double PI =
    3.14159265358979323846;

static constexpr double WGS84_A =
    6378137.0;

static constexpr double WGS84_B =
    6356752.314245;

static constexpr double WGS84_E2 =
    (WGS84_A * WGS84_A -
     WGS84_B * WGS84_B) /
    (WGS84_A * WGS84_A);


// --------------------------------------------------
// ECEF
// --------------------------------------------------

struct ECEF
{
    double x;
    double y;
    double z;
};


// --------------------------------------------------
// Calculate ECEF
// --------------------------------------------------

static ECEF calculateECEF(
    double latitude,
    double longitude,
    double elevation)
{
    double lat =
        latitude * PI / 180.0;

    double lon =
        longitude * PI / 180.0;

    double sinLat = std::sin(lat);
    double cosLat = std::cos(lat);

    double sinLon = std::sin(lon);
    double cosLon = std::cos(lon);

    double N =
        WGS84_A /
        std::sqrt(
            1.0 -
            WGS84_E2 *
            sinLat *
            sinLat
        );

    ECEF result{};

    result.x =
        (N + elevation) *
        cosLat *
        cosLon;

    result.y =
        (N + elevation) *
        cosLat *
        sinLon;

    result.z =
        (N * (1.0 - WGS84_E2) +
         elevation) *
        sinLat;

    return result;
}


// --------------------------------------------------
// Add External GLB
// --------------------------------------------------

bool TilesetMerger::addExternalGLB(
    const std::string& existingTileset,
    const std::string& glbFile,
    const std::string& modelName,
    double latitude,
    double longitude,
    double elevation)
{
    std::cout
        << "\n============================================\n"
        << " ADD EXTERNAL GLB TO EXISTING TILESET\n"
        << "============================================\n";

    // --------------------------------------------------
    // STEP 1 : Check existing tileset
    // --------------------------------------------------

    if (!fs::exists(existingTileset))
    {
        std::cerr
            << "\nERROR: Existing tileset does not exist:\n"
            << existingTileset
            << "\n";

        return false;
    }

    // --------------------------------------------------
    // STEP 2 : Check GLB
    // --------------------------------------------------

    if (!fs::exists(glbFile))
    {
        std::cerr
            << "\nERROR: External GLB does not exist:\n"
            << glbFile
            << "\n";

        return false;
    }

    std::cout
        << "\nExisting tileset:\n"
        << existingTileset
        << "\n";

    std::cout
        << "External GLB:\n"
        << glbFile
        << "\n";

    // --------------------------------------------------
    // STEP 3 : Create B3DM directory
    // --------------------------------------------------

    fs::path tilesetPath(existingTileset);

    fs::path workspace =
        tilesetPath.parent_path();

    fs::path b3dmDirectory =
        workspace / "b3dm";

    fs::create_directories(b3dmDirectory);

    // --------------------------------------------------
    // STEP 4 : GLB -> B3DM
    // --------------------------------------------------

    fs::path b3dmPath =
        b3dmDirectory /
        (modelName + ".b3dm");

    std::cout
        << "\n[1] Converting GLB -> B3DM...\n";

    std::cout
        << "Output:\n"
        << b3dmPath.string()
        << "\n";

    B3DMWriter writer;

    if (!writer.writeB3DM(
            glbFile,
            b3dmPath.string()))
    {
        std::cerr
            << "\nERROR: Failed to create B3DM.\n";

        return false;
    }

    std::cout
        << "B3DM created successfully.\n";

    // --------------------------------------------------
    // STEP 5 : Add B3DM to existing tileset
    // --------------------------------------------------

    std::cout
        << "\n[2] Adding B3DM to existing tileset...\n";

    if (!addB3DMToTileset(
            existingTileset,
            modelName + ".b3dm",
            latitude,
            longitude,
            elevation))
    {
        std::cerr
            << "\nERROR: Failed to update tileset.\n";

        return false;
    }

    // --------------------------------------------------
    // SUCCESS
    // --------------------------------------------------

    std::cout
        << "\n============================================\n"
        << " EXTERNAL MODEL ADDED SUCCESSFULLY\n"
        << "============================================\n";

    std::cout
        << "Model     : "
        << modelName
        << "\n";

    std::cout
        << "B3DM      : "
        << b3dmPath.string()
        << "\n";

    std::cout
        << "Tileset   : "
        << existingTileset
        << "\n";

    std::cout
        << "Latitude  : "
        << latitude
        << "\n";

    std::cout
        << "Longitude : "
        << longitude
        << "\n";

    std::cout
        << "Elevation : "
        << elevation
        << " m\n";

    std::cout
        << "============================================\n";

    return true;
}


// --------------------------------------------------
// Add B3DM to Existing Tileset
// --------------------------------------------------

bool TilesetMerger::addB3DMToTileset(
    const std::string& existingTileset,
    const std::string& b3dmFileName,
    double latitude,
    double longitude,
    double elevation)
{
    // --------------------------------------------------
    // Read existing tileset
    // --------------------------------------------------

    std::ifstream input(existingTileset);

    if (!input.is_open())
    {
        std::cerr
            << "ERROR: Cannot open existing tileset.\n";

        return false;
    }

    std::stringstream buffer;

    buffer << input.rdbuf();

    input.close();

    std::string json =
        buffer.str();

    // --------------------------------------------------
    // Calculate ECEF
    // --------------------------------------------------

    ECEF ecef =
        calculateECEF(
            latitude,
            longitude,
            elevation);

    // --------------------------------------------------
    // Calculate ENU
    // --------------------------------------------------

    double lat =
        latitude * PI / 180.0;

    double lon =
        longitude * PI / 180.0;

    double sinLat = std::sin(lat);
    double cosLat = std::cos(lat);

    double sinLon = std::sin(lon);
    double cosLon = std::cos(lon);

    double eastX = -sinLon;
    double eastY =  cosLon;
    double eastZ =  0.0;

    double northX =
        -sinLat * cosLon;

    double northY =
        -sinLat * sinLon;

    double northZ =
        cosLat;

    double upX =
        cosLat * cosLon;

    double upY =
        cosLat * sinLon;

    double upZ =
        sinLat;

    // --------------------------------------------------
    // Find root
    // --------------------------------------------------

    std::size_t rootPosition =
        json.find("\"root\"");

    if (rootPosition == std::string::npos)
    {
        std::cerr
            << "ERROR: root not found in tileset.\n";

        return false;
    }

    // --------------------------------------------------
    // Find children
    // --------------------------------------------------

    std::size_t childrenPosition =
        json.find(
            "\"children\"",
            rootPosition);

    if (childrenPosition == std::string::npos)
    {
        std::cerr
            << "ERROR: children array not found.\n";

        return false;
    }

    // --------------------------------------------------
    // Find closing ] of children array
    // --------------------------------------------------

    std::size_t arrayStart =
        json.find(
            '[',
            childrenPosition);

    if (arrayStart == std::string::npos)
    {
        std::cerr
            << "ERROR: children array opening bracket not found.\n";

        return false;
    }

    std::size_t arrayEnd =
        json.find(
            ']',
            arrayStart);

    if (arrayEnd == std::string::npos)
    {
        std::cerr
            << "ERROR: children array closing bracket not found.\n";

        return false;
    }

    // --------------------------------------------------
    // Build new child
    // --------------------------------------------------

    std::ostringstream child;

    child
        << std::fixed
        << std::setprecision(10);

    child << "\n    {\n";

    // Bounding volume
    child << "      \"boundingVolume\": {\n";
    child << "        \"box\": [\n";
    child << "          0, 0, 0,\n";
    child << "          10, 0, 0,\n";
    child << "          0, 10, 0,\n";
    child << "          0, 0, 10\n";
    child << "        ]\n";
    child << "      },\n";

    child << "      \"geometricError\": 0,\n";

    // Transform
    child << "      \"transform\": [\n";

    child << "        "
          << eastX << ", "
          << eastY << ", "
          << eastZ << ", 0,\n";

    child << "        "
          << northX << ", "
          << northY << ", "
          << northZ << ", 0,\n";

    child << "        "
          << upX << ", "
          << upY << ", "
          << upZ << ", 0,\n";

    child << "        "
          << ecef.x << ", "
          << ecef.y << ", "
          << ecef.z << ", 1\n";

    child << "      ],\n";

    // Content
    child << "      \"content\": {\n";

    child << "        \"uri\": \"b3dm/"
          << b3dmFileName
          << "\"\n";

    child << "      }\n";

    child << "    }";

    // --------------------------------------------------
    // Add comma if existing children exist
    // --------------------------------------------------

    std::string existingChildren =
        json.substr(
            arrayStart + 1,
            arrayEnd - arrayStart - 1);

    bool hasExistingChildren = false;

    for (char c : existingChildren)
    {
        if (!std::isspace(
                static_cast<unsigned char>(c)))
        {
            hasExistingChildren = true;
            break;
        }
    }

    std::string insertion;

    if (hasExistingChildren)
    {
        insertion =
            ",\n" +
            child.str();
    }
    else
    {
        insertion =
            "\n" +
            child.str() +
            "\n    ";
    }

    // --------------------------------------------------
    // Insert child
    // --------------------------------------------------

    json.insert(
        arrayEnd,
        insertion);

    // --------------------------------------------------
    // Write updated tileset
    // --------------------------------------------------

    std::ofstream output(existingTileset);

    if (!output.is_open())
    {
        std::cerr
            << "ERROR: Cannot write tileset.\n";

        return false;
    }

    output << json;

    output.close();

    std::cout
        << "\nExisting tileset updated successfully.\n";

    std::cout
        << "Added content: b3dm/"
        << b3dmFileName
        << "\n";

    return true;
}