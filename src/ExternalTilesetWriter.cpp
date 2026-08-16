#include "ExternalTilesetWriter.h"

#include <fstream>
#include <iostream>
#include <cmath>
#include <iomanip>

static constexpr double PI = 3.14159265358979323846;

static constexpr double WGS84_A = 6378137.0;
static constexpr double WGS84_B = 6356752.314245;

static constexpr double WGS84_E2 =
    (WGS84_A * WGS84_A - WGS84_B * WGS84_B) /
    (WGS84_A * WGS84_A);

bool ExternalTilesetWriter::writeTileset(
    const std::string& b3dmFileName,
    double latitude,
    double longitude,
    double elevation,
    const std::string& outputFile)
{
    double lat = latitude * PI / 180.0;
    double lon = longitude * PI / 180.0;

    double sinLat = std::sin(lat);
    double cosLat = std::cos(lat);
    double sinLon = std::sin(lon);
    double cosLon = std::cos(lon);

    double N =
        WGS84_A /
        std::sqrt(1.0 - WGS84_E2 * sinLat * sinLat);

    double x =
        (N + elevation) *
        cosLat *
        cosLon;

    double y =
        (N + elevation) *
        cosLat *
        sinLon;

    double z =
        (N * (1.0 - WGS84_E2) + elevation) *
        sinLat;

    // ENU basis
    double eastX  = -sinLon;
    double eastY  =  cosLon;
    double eastZ  =  0.0;

    double northX = -sinLat * cosLon;
    double northY = -sinLat * sinLon;
    double northZ =  cosLat;

    double upX = cosLat * cosLon;
    double upY = cosLat * sinLon;
    double upZ = sinLat;

    std::ofstream out(outputFile);

    if (!out)
    {
        std::cerr
            << "Cannot create external tileset: "
            << outputFile
            << std::endl;

        return false;
    }

    out << std::fixed << std::setprecision(10);

    // A generous bounding box for the external model.
    constexpr double HALF_SIZE = 500.0;

    out << "{\n";

    out << "  \"asset\": {\n";
    out << "    \"version\": \"1.1\"\n";
    out << "  },\n";

    out << "  \"geometricError\": 500,\n";

    out << "  \"root\": {\n";

    out << "    \"boundingVolume\": {\n";
    out << "      \"box\": [\n";

    out << "        "
        << x << ","
        << y << ","
        << z << ",\n";

    out << "        "
        << HALF_SIZE << ",0,0,\n";

    out << "        0,"
        << HALF_SIZE
        << ",0,\n";

    out << "        0,0,"
        << HALF_SIZE
        << "\n";

    out << "      ]\n";
    out << "    },\n";

    out << "    \"geometricError\": 0,\n";

    out << "    \"refine\": \"ADD\",\n";

    out << "    \"children\": [\n";

    out << "      {\n";

    out << "        \"boundingVolume\": {\n";
    out << "          \"box\": [\n";

    out << "            0,0,0,\n";
    out << "            " << HALF_SIZE << ",0,0,\n";
    out << "            0," << HALF_SIZE << ",0,\n";
    out << "            0,0," << HALF_SIZE << "\n";

    out << "          ]\n";
    out << "        },\n";

    out << "        \"geometricError\": 0,\n";

    out << "        \"transform\": [\n";

    out << "          "
        << eastX << ","
        << eastY << ","
        << eastZ << ",0,\n";

    out << "          "
        << northX << ","
        << northY << ","
        << northZ << ",0,\n";

    out << "          "
        << upX << ","
        << upY << ","
        << upZ << ",0,\n";

    out << "          "
        << x << ","
        << y << ","
        << z << ",1\n";

    out << "        ],\n";

    out << "        \"content\": {\n";

    out << "          \"uri\": \""
        << b3dmFileName
        << "\"\n";

    out << "        }\n";

    out << "      }\n";

    out << "    ]\n";

    out << "  }\n";

    out << "}\n";

    out.close();

    std::cout
        << "\nExternal tileset written: "
        << outputFile
        << std::endl;

    return true;
}