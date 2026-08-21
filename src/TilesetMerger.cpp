#include "TilesetMerger.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <cmath>
#include <iomanip>
#include <cctype>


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
// Read complete file
// --------------------------------------------------

static bool readFile(
    const std::string& filename,
    std::string& content
)
{
    std::ifstream in(filename);

    if (!in)
        return false;

    std::ostringstream buffer;

    buffer << in.rdbuf();

    content = buffer.str();

    return true;
}


// --------------------------------------------------
// Find root.children array
// --------------------------------------------------

static bool findRootChildrenArray(
    const std::string& json,
    size_t& arrayStart,
    size_t& arrayEnd
)
{
    // --------------------------------------------------
    // Find "root"
    // --------------------------------------------------

    size_t rootPos =
        json.find("\"root\"");

    if (rootPos == std::string::npos)
        return false;


    // --------------------------------------------------
    // Find "children" after root
    // --------------------------------------------------

    size_t childrenPos =
        json.find(
            "\"children\"",
            rootPos
        );

    if (childrenPos == std::string::npos)
        return false;


    // --------------------------------------------------
    // Find opening [
    // --------------------------------------------------

    size_t start =
        json.find(
            '[',
            childrenPos
        );

    if (start == std::string::npos)
        return false;


    // --------------------------------------------------
    // Find matching ]
    // --------------------------------------------------

    int depth = 0;

    bool insideString = false;

    bool escaped = false;


    for (
        size_t i = start;
        i < json.size();
        ++i
    )
    {
        char c = json[i];


        // ----------------------------------------------
        // Inside JSON string
        // ----------------------------------------------

        if (insideString)
        {
            if (escaped)
            {
                escaped = false;
            }
            else if (c == '\\')
            {
                escaped = true;
            }
            else if (c == '"')
            {
                insideString = false;
            }

            continue;
        }


        // ----------------------------------------------
        // Start JSON string
        // ----------------------------------------------

        if (c == '"')
        {
            insideString = true;
            continue;
        }


        // ----------------------------------------------
        // Array depth
        // ----------------------------------------------

        if (c == '[')
        {
            depth++;
        }
        else if (c == ']')
        {
            depth--;

            if (depth == 0)
            {
                arrayStart = start;
                arrayEnd = i;

                return true;
            }
        }
    }


    return false;
}


// --------------------------------------------------
// Calculate ECEF + ENU transform
//
// EXACTLY follows your
// ExternalTilesetWriter.cpp
// --------------------------------------------------

static void calculateTransform(
    double latitude,
    double longitude,
    double elevation,

    double& x,
    double& y,
    double& z,

    double& eastX,
    double& eastY,
    double& eastZ,

    double& northX,
    double& northY,
    double& northZ,

    double& upX,
    double& upY,
    double& upZ
)
{
    double lat =
        latitude *
        PI /
        180.0;

    double lon =
        longitude *
        PI /
        180.0;


    double sinLat =
        std::sin(lat);

    double cosLat =
        std::cos(lat);

    double sinLon =
        std::sin(lon);

    double cosLon =
        std::cos(lon);


    // --------------------------------------------------
    // Radius of curvature
    // --------------------------------------------------

    double N =
        WGS84_A /
        std::sqrt(
            1.0 -
            WGS84_E2 *
            sinLat *
            sinLat
        );


    // --------------------------------------------------
    // ECEF
    // --------------------------------------------------

    x =
        (N + elevation) *
        cosLat *
        cosLon;

    y =
        (N + elevation) *
        cosLat *
        sinLon;

    z =
        (N *
         (1.0 - WGS84_E2) +
         elevation) *
        sinLat;


    // --------------------------------------------------
    // ENU basis
    // --------------------------------------------------

    // East

    eastX = -sinLon;
    eastY =  cosLon;
    eastZ =  0.0;


    // North

    northX =
        -sinLat *
        cosLon;

    northY =
        -sinLat *
        sinLon;

    northZ =
        cosLat;


    // Up

    upX =
        cosLat *
        cosLon;

    upY =
        cosLat *
        sinLon;

    upZ =
        sinLat;
}


// --------------------------------------------------
// Add external B3DM to existing tileset
// --------------------------------------------------

bool TilesetMerger::addExternalB3DM(
    const std::string& tilesetFile,
    const std::string& b3dmFileName,
    double latitude,
    double longitude,
    double elevation
)
{
    // --------------------------------------------------
    // Read tileset
    // --------------------------------------------------

    std::string json;


    if (!readFile(
            tilesetFile,
            json))
    {
        std::cerr
            << "ERROR: Cannot read tileset:\n"
            << tilesetFile
            << "\n";

        return false;
    }


    // --------------------------------------------------
    // Find root.children
    // --------------------------------------------------

    size_t childrenStart = 0;
    size_t childrenEnd = 0;


    if (!findRootChildrenArray(
            json,
            childrenStart,
            childrenEnd))
    {
        std::cerr
            << "ERROR: Could not find "
               "root.children in tileset.json\n";

        return false;
    }


    // --------------------------------------------------
    // Calculate ECEF + ENU
    // --------------------------------------------------

    double x = 0.0;
    double y = 0.0;
    double z = 0.0;


    double eastX = 0.0;
    double eastY = 0.0;
    double eastZ = 0.0;


    double northX = 0.0;
    double northY = 0.0;
    double northZ = 0.0;


    double upX = 0.0;
    double upY = 0.0;
    double upZ = 0.0;


    calculateTransform(
        latitude,
        longitude,
        elevation,

        x,
        y,
        z,

        eastX,
        eastY,
        eastZ,

        northX,
        northY,
        northZ,

        upX,
        upY,
        upZ
    );


    // --------------------------------------------------
    // Same HALF_SIZE as ExternalTilesetWriter
    // --------------------------------------------------

    constexpr double HALF_SIZE =
        500.0;


    // --------------------------------------------------
    // Build new child JSON
    // --------------------------------------------------

    std::ostringstream child;


    child
        << std::fixed
        << std::setprecision(10);


    child
        << "\n"
        << "      {\n";


    // --------------------------------------------------
    // Bounding volume
    // --------------------------------------------------

    child
        << "        \"boundingVolume\": {\n";

    child
        << "          \"box\": [\n";

    child
        << "            0,0,0,\n";

    child
        << "            "
        << HALF_SIZE
        << ",0,0,\n";

    child
        << "            0,"
        << HALF_SIZE
        << ",0,\n";

    child
        << "            0,0,"
        << HALF_SIZE
        << "\n";

    child
        << "          ]\n";

    child
        << "        },\n";


    // --------------------------------------------------
    // Geometric error
    // --------------------------------------------------

    child
        << "        \"geometricError\": 0,\n";


    // --------------------------------------------------
    // ENU -> ECEF transform
    // --------------------------------------------------

    child
        << "        \"transform\": [\n";


    child
        << "          "
        << eastX << ","
        << eastY << ","
        << eastZ
        << ",0,\n";


    child
        << "          "
        << northX << ","
        << northY << ","
        << northZ
        << ",0,\n";


    child
        << "          "
        << upX << ","
        << upY << ","
        << upZ
        << ",0,\n";


    child
        << "          "
        << x << ","
        << y << ","
        << z
        << ",1\n";


    child
        << "        ],\n";


    // --------------------------------------------------
    // B3DM content
    // --------------------------------------------------
    //
    // IMPORTANT:
    //
    // The B3DM is inside:
    //
    //     workspace/b3dm/
    //
    // Therefore the URI must be:
    //
    //     b3dm/<filename>.b3dm
    //
    // --------------------------------------------------

    child
        << "        \"content\": {\n";


    child
        << "          \"uri\": \"b3dm/"
        << b3dmFileName
        << "\"\n";


    child
        << "        }\n";


    child
        << "      }";


    std::string newChild =
        child.str();


    // --------------------------------------------------
    // Check if root.children already contains children
    // --------------------------------------------------

    size_t contentStart =
        childrenStart + 1;


    while (
        contentStart < childrenEnd &&
        std::isspace(
            static_cast<unsigned char>(
                json[contentStart]
            )
        )
    )
    {
        contentStart++;
    }


    bool hasChildren =
        contentStart < childrenEnd;


    // --------------------------------------------------
    // Build insertion
    // --------------------------------------------------

    std::string insertion;


    if (hasChildren)
    {
        insertion =
            ",\n" +
            newChild;
    }
    else
    {
        insertion =
            "\n" +
            newChild +
            "\n    ";
    }


    // --------------------------------------------------
    // Insert child BEFORE closing ]
    // --------------------------------------------------

    json.insert(
        childrenEnd,
        insertion
    );


    // --------------------------------------------------
    // Write modified tileset
    // --------------------------------------------------

    std::ofstream out(
        tilesetFile,
        std::ios::trunc
    );


    if (!out)
    {
        std::cerr
            << "ERROR: Cannot write tileset:\n"
            << tilesetFile
            << "\n";

        return false;
    }


    out
        << json;


    out.close();


    // --------------------------------------------------
    // Success
    // --------------------------------------------------

    std::cout
        << "\n========================================\n"
        << " External B3DM Added Successfully\n"
        << "========================================\n";


    std::cout
        << "Tileset   : "
        << tilesetFile
        << "\n";


    std::cout
        << "B3DM      : "
        << b3dmFileName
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


    return true;
}