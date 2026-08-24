#include "ExternalTilesetWriter.h"
#include "B3DMWriter.h"

#include <fstream>
#include <iostream>
#include <iomanip>
#include <cmath>
#include <filesystem>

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
    std::cout << "\n========== ECEF CALCULATION ==========\n";

    std::cout << "Latitude  : "
              << latitude
              << "\n";

    std::cout << "Longitude : "
              << longitude
              << "\n";

    std::cout << "Elevation : "
              << elevation
              << "\n";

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

    std::cout << std::fixed
              << std::setprecision(6);

    std::cout << "\nECEF result:\n";

    std::cout << "X = "
              << result.x
              << "\n";

    std::cout << "Y = "
              << result.y
              << "\n";

    std::cout << "Z = "
              << result.z
              << "\n";

    std::cout << "======================================\n";

    return result;
}


// --------------------------------------------------
// Create standalone 3D Tiles
// --------------------------------------------------

bool ExternalTilesetWriter::createTilesetFromGLB(
    const std::string& glbFile,
    const std::string& outputDirectory,
    const std::string& modelName,
    double latitude,
    double longitude,
    double elevation)
{
    std::cout
        << "\n\n============================================\n"
        << " EXTERNAL GLB -> 3D TILES DEBUG\n"
        << "============================================\n";


    // --------------------------------------------------
    // STEP 1 : GLB
    // --------------------------------------------------

    std::cout
        << "\n[STEP 1] Checking GLB...\n";

    std::cout
        << "GLB path:\n"
        << glbFile
        << "\n";

    if (!fs::exists(glbFile))
    {
        std::cerr
            << "\nERROR: GLB DOES NOT EXIST!\n";

        return false;
    }

    std::cout
        << "GLB exists: YES\n";

    std::cout
        << "GLB size: "
        << fs::file_size(glbFile)
        << " bytes\n";


    if (fs::path(glbFile).extension() != ".glb")
    {
        std::cerr
            << "ERROR: File is not .glb\n";

        return false;
    }

    std::cout
        << "GLB extension: OK\n";


    // --------------------------------------------------
    // STEP 2 : OUTPUT DIRECTORY
    // --------------------------------------------------

    std::cout
        << "\n[STEP 2] Creating output directory...\n";

    std::cout
        << "Output:\n"
        << outputDirectory
        << "\n";

    try
    {
        fs::create_directories(
            outputDirectory + "/b3dm"
        );
    }
    catch (const std::exception& e)
    {
        std::cerr
            << "ERROR creating output directory: "
            << e.what()
            << "\n";

        return false;
    }

    std::cout
        << "Output directory: OK\n";


    // --------------------------------------------------
    // STEP 3 : B3DM
    // --------------------------------------------------

    const std::string b3dmFile =
        outputDirectory +
        "/b3dm/" +
        modelName +
        ".b3dm";

    std::cout
        << "\n[STEP 3] GLB -> B3DM\n";

    std::cout
        << "Input GLB:\n"
        << glbFile
        << "\n";

    std::cout
        << "Output B3DM:\n"
        << b3dmFile
        << "\n";

    B3DMWriter b3dmWriter;

    bool b3dmResult =
        b3dmWriter.writeB3DM(
            glbFile,
            b3dmFile
        );

    if (!b3dmResult)
    {
        std::cerr
            << "\nERROR: B3DM CREATION FAILED!\n";

        return false;
    }

    if (!fs::exists(b3dmFile))
    {
        std::cerr
            << "\nERROR: B3DM writer returned success,\n"
            << "but B3DM file does not exist!\n";

        return false;
    }

    std::cout
        << "B3DM created successfully.\n";

    std::cout
        << "B3DM size: "
        << fs::file_size(b3dmFile)
        << " bytes\n";


    // --------------------------------------------------
    // STEP 4 : ECEF
    // --------------------------------------------------

    std::cout
        << "\n[STEP 4] Calculating geographic position...\n";

    ECEF ecef =
        calculateECEF(
            latitude,
            longitude,
            elevation
        );


    // --------------------------------------------------
    // STEP 5 : TILESET
    // --------------------------------------------------

    const std::string tilesetFile =
        outputDirectory +
        "/tileset.json";

    std::cout
        << "\n[STEP 5] Creating tileset.json...\n";

    std::cout
        << "Tileset path:\n"
        << tilesetFile
        << "\n";


    if (!writeTileset(
            modelName + ".b3dm",
            tilesetFile,
            latitude,
            longitude,
            elevation))
    {
        std::cerr
            << "\nERROR: TILESET CREATION FAILED!\n";

        return false;
    }


    if (!fs::exists(tilesetFile))
    {
        std::cerr
            << "\nERROR: tileset.json does not exist!\n";

        return false;
    }

    std::cout
        << "tileset.json created successfully.\n";

    std::cout
        << "tileset.json size: "
        << fs::file_size(tilesetFile)
        << " bytes\n";


    // --------------------------------------------------
    // FINAL CHECK
    // --------------------------------------------------

    std::cout
        << "\n============================================\n"
        << " EXTERNAL TILESET CREATED\n"
        << "============================================\n";

    std::cout
        << "Model      : "
        << modelName
        << "\n";

    std::cout
        << "GLB        : "
        << glbFile
        << "\n";

    std::cout
        << "B3DM       : "
        << b3dmFile
        << "\n";

    std::cout
        << "Tileset    : "
        << tilesetFile
        << "\n";

    std::cout
        << "Latitude   : "
        << latitude
        << "\n";

    std::cout
        << "Longitude  : "
        << longitude
        << "\n";

    std::cout
        << "Elevation  : "
        << elevation
        << "\n";

    std::cout
        << "ECEF       : "
        << ecef.x << ", "
        << ecef.y << ", "
        << ecef.z
        << "\n";

    std::cout
        << "============================================\n";

    return true;
}


// --------------------------------------------------
// Write tileset
// --------------------------------------------------

bool ExternalTilesetWriter::writeTileset(
    const std::string& b3dmFileName,
    const std::string& outputTileset,
    double latitude,
    double longitude,
    double elevation)
{
    std::cout
        << "\n---------- WRITE TILESET ----------\n";


    // --------------------------------------------------
    // ECEF
    // --------------------------------------------------

    ECEF ecef =
        calculateECEF(
            latitude,
            longitude,
            elevation
        );


    // --------------------------------------------------
    // ENU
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


    std::cout
        << "\nENU basis:\n";

    std::cout
        << "East  : "
        << eastX << ", "
        << eastY << ", "
        << eastZ << "\n";

    std::cout
        << "North : "
        << northX << ", "
        << northY << ", "
        << northZ << "\n";

    std::cout
        << "Up    : "
        << upX << ", "
        << upY << ", "
        << upZ << "\n";


    // --------------------------------------------------
    // Open tileset
    // --------------------------------------------------

    std::ofstream out(outputTileset);

    if (!out)
    {
        std::cerr
            << "ERROR: Cannot create:\n"
            << outputTileset
            << "\n";

        return false;
    }


    out << std::fixed
        << std::setprecision(10);


    // --------------------------------------------------
    // JSON
    // --------------------------------------------------

    out << "{\n";

    out << "  \"asset\": {\n";
    out << "    \"version\": \"1.1\"\n";
    out << "  },\n";

    out << "  \"geometricError\": 1000,\n";

    out << "  \"root\": {\n";


    // --------------------------------------------------
    // LOCAL bounding volume
    // --------------------------------------------------

  // --------------------------------------------------
// Bounding volume
//
// The GLB is approximately:
//
// X: -0.50 ... +0.50
// Y: -0.14 ... +0.14
// Z: -0.31 ... +0.31
//
// Give it a safe 10 meter bounding box.
// --------------------------------------------------

const double halfSize = 10.0;

out << "    \"boundingVolume\": {\n";

out << "      \"box\": [\n";

out << "        0,0,0,\n";

out << "        " << halfSize << ",0,0,\n";

out << "        0," << halfSize << ",0,\n";

out << "        0,0," << halfSize << "\n";

out << "      ]\n";

out << "    },\n";


    out << "    \"geometricError\": 0,\n";


    // --------------------------------------------------
    // Transform
    // --------------------------------------------------

    out << "    \"transform\": [\n";

    out << "      "
        << eastX << ","
        << eastY << ","
        << eastZ << ",0,\n";

    out << "      "
        << northX << ","
        << northY << ","
        << northZ << ",0,\n";

    out << "      "
        << upX << ","
        << upY << ","
        << upZ << ",0,\n";

    out << "      "
        << ecef.x << ","
        << ecef.y << ","
        << ecef.z << ",1\n";

    out << "    ],\n";


    // --------------------------------------------------
    // Content
    // --------------------------------------------------

    out << "    \"content\": {\n";

    out << "      \"uri\": \"b3dm/"
        << b3dmFileName
        << "\"\n";

    out << "    }\n";


    out << "  }\n";

    out << "}\n";

    out.close();


    std::cout
        << "\nTileset JSON written successfully.\n";

    std::cout
        << "Content URI: b3dm/"
        << b3dmFileName
        << "\n";

    std::cout
        << "-----------------------------------\n";

    return true;
}