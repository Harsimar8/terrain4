#include <iostream>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <regex>
#include "GLTFWriter.h"
#include "OsmReader.h"
#include "TileBuilder.h"
#include "TerrainInputWriter.h"
#include "CoordinateConverter.h"
#include "MeshBuilder.h"
#include "B3DMWriter.h"
#include "TilesetWriter.h"
#include "iomanip"
#include <filesystem>
#include <algorithm>
#include <vector>
#include "ExternalTilesetWriter.h"
#include "TilesetMerger.h"

namespace fs = std::filesystem;

// --------------------------------------------------
// Terrain data
// --------------------------------------------------
struct TerrainData
{
    double tileCenterElevation = 0.0;
    std::unordered_map<int, double> buildingElevations;
};

TerrainData loadTerrainData(const std::string &filename)
{
    TerrainData data;

    std::ifstream file(filename);

    if (!file.is_open())
    {
        std::cout << "Cannot open " << filename << std::endl;
        return data;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    std::string text = buffer.str();

    std::regex centerRegex(
        R"REGEX("tileCenterElevation"\s*:\s*([-0-9.]+))REGEX");

    std::smatch match;

    if (std::regex_search(text, match, centerRegex))
    {
        data.tileCenterElevation = std::stod(match[1]);
    }

    // FIXED REGEX
    std::regex entryRegex(
        R"REGEX("([0-9]+)"\s*:\s*([-0-9.]+))REGEX");

    auto begin =
        std::sregex_iterator(
            text.begin(),
            text.end(),
            entryRegex);

    auto end = std::sregex_iterator();

    for (auto it = begin; it != end; ++it)
    {
        int id = std::stoi((*it)[1]);
        double h = std::stod((*it)[2]);

        data.buildingElevations[id] = h;
    }

    return data;
}
int option1_CompletePipeline();
void option2_GenerateTerrainInput();
void option3_GenerateElevation();
void option4_GenerateGLB();
void option5_GenerateB3DM();
void option6_ExternalGLBTo3DTiles();
void option7_AddExternalGLBToExistingTileset();

std::string chooseOSMFile()
{
    std::cout << "\nAvailable OSM files:\n";
    std::cout << "1. dehradun_buildings.osm\n";
    std::cout << "2. jaipur_buildings.osm\n";
    std::cout << "3. test.osm\n\n";

    int choice;
    std::cout << "Select OSM file: ";
    std::cin >> choice;

    switch (choice)
    {
    case 1:
        return "../data/dehradun_buildings.osm";
    case 2:
        return "../data/jaipur_buildings.osm";
    case 3:
        return "../data/test.osm";
    default:
        return "../data/dehradun_buildings.osm";
    }
}

std::string getWorkspaceName(const std::string &osmFile)
{
    fs::path p(osmFile);
    return p.stem().string(); // dehradun_buildings.osm -> dehradun_buildings
}
std::string chooseExternalGLB()
{
    const std::string glbDirectory = "../data/glbs";

    if (!fs::exists(glbDirectory))
    {
        std::cout
            << "\nERROR: GLB directory does not exist:\n"
            << glbDirectory
            << "\n";

        return "";
    }

    std::vector<fs::path> glbFiles;

    for (const auto &entry :
         fs::directory_iterator(glbDirectory))
    {
        if (!entry.is_regular_file())
            continue;

        if (entry.path().extension() == ".glb")
        {
            glbFiles.push_back(entry.path());
        }
    }

    if (glbFiles.empty())
    {
        std::cout
            << "\nNo GLB files found in:\n"
            << glbDirectory
            << "\n";

        return "";
    }

    std::sort(
        glbFiles.begin(),
        glbFiles.end());

    std::cout
        << "\nAvailable external GLB models:\n"
        << "----------------------------------------\n";

    for (size_t i = 0;
         i < glbFiles.size();
         ++i)
    {
        std::cout
            << (i + 1)
            << ". "
            << glbFiles[i].filename().string()
            << "\n";
    }

    std::cout
        << "\n0. Cancel\n\n";

    int choice;

    std::cout
        << "Select GLB model: ";

    std::cin >> choice;

    if (choice == 0)
        return "";

    if (choice < 1 ||
        choice >
            static_cast<int>(glbFiles.size()))
    {
        std::cout
            << "Invalid selection.\n";

        return "";
    }

    return glbFiles[choice - 1].string();
}

std::string chooseExistingWorkspace()
{
    const std::string outputDirectory = "../output";

    if (!fs::exists(outputDirectory))
    {
        std::cout
            << "\nERROR: Output directory does not exist:\n"
            << outputDirectory
            << "\n";

        return "";
    }

    std::vector<fs::path> workspaces;

    // Find folders inside ../output
    for (const auto &entry :
         fs::directory_iterator(outputDirectory))
    {
        if (!entry.is_directory())
            continue;

        // We only want workspaces that already contain tileset.json
        fs::path tilesetFile =
            entry.path() / "tileset.json";

        if (fs::exists(tilesetFile))
        {
            workspaces.push_back(entry.path());
        }
    }

    if (workspaces.empty())
    {
        std::cout
            << "\nNo existing 3D Tiles workspaces found.\n";

        std::cout
            << "A workspace must contain:\n"
            << "../output/<workspace>/tileset.json\n";

        return "";
    }

    // Sort alphabetically
    std::sort(
        workspaces.begin(),
        workspaces.end());

    std::cout
        << "\nAvailable existing workspaces:\n"
        << "----------------------------------------\n";

    for (size_t i = 0;
         i < workspaces.size();
         ++i)
    {
        std::cout
            << (i + 1)
            << ". "
            << workspaces[i].filename().string()
            << "\n";
    }

    std::cout
        << "\n0. Cancel\n\n";

    int choice;

    std::cout
        << "Select workspace: ";

    std::cin >> choice;

    if (choice == 0)
        return "";

    if (choice < 1 ||
        choice >
            static_cast<int>(workspaces.size()))
    {
        std::cout
            << "Invalid selection.\n";

        return "";
    }

    return workspaces[choice - 1].string();
}

int option1_CompletePipeline()
{
    OsmReader reader;

    std::string osmFile = chooseOSMFile();

    if (!reader.load(osmFile))
    {
        std::cout << "Cannot open OSM file" << std::endl;
        return 1;
    }

    std::string workspace = "../output/" + getWorkspaceName(osmFile);

    fs::create_directories(workspace + "/terrain_input");
    fs::create_directories(workspace + "/elevations");
    fs::create_directories(workspace + "/glb");
    fs::create_directories(workspace + "/b3dm");
    fs::create_directories(workspace + "/merged_glb");

    std::cout << "Workspace: " << workspace << std::endl;

    const auto &nodes = reader.getNodes();
    const auto &buildings = reader.getBuildings();
    int heightCount = 0;
    int levelCount = 0;

    std::cout << "\nBuildings that contain height or levels tags:\n";

    std::cout << "\nBuildings with height tag: " << heightCount << std::endl;
    std::cout << "Buildings with levels tag: " << levelCount << std::endl;

    TileBuilder tileBuilder;
    auto tiles = tileBuilder.buildTiles(buildings, nodes, 250.0);

    // --------------------------------------------------
    // Generate terrain input JSON files
    // --------------------------------------------------
    for (size_t tileIndex = 0; tileIndex < tiles.size(); ++tileIndex)
    {
        std::string terrainFile =
            workspace + "/terrain_input/tile_" +
            std::to_string(tileIndex) +
            "_terrain_input.json";

        writeTileTerrainInput(
            tiles[tileIndex],
            buildings,
            nodes,
            terrainFile);
    }

    std::cout << "Terrain input JSON files generated: "
              << tiles.size()
              << std::endl;

    // --------------------------------------------------
    // Generate elevation JSON files automatically
    // --------------------------------------------------
    std::cout << "Sampling terrain elevations..." << std::endl;

    std::string command =
        "node ../elevations/sampleTerrain.js \"" +
        workspace +
        "\"";

    int result = system(command.c_str());
    if (result != 0)
    {
        std::cout << "Terrain sampling failed." << std::endl;
        return 1;
    }

    std::cout << "Elevation JSON files generated." << std::endl;

    std::cout << "Total buildings: " << buildings.size() << std::endl;
    std::cout << "Total tiles: " << tiles.size() << std::endl;

    size_t totalAssigned = 0;
    std::vector<double> tileElevations(tiles.size(), 0.0);

    for (size_t tileIndex = 0; tileIndex < tiles.size(); ++tileIndex)
    {
        const Tile &tile = tiles[tileIndex];

        totalAssigned += tile.buildingIndices.size();

        std::string elevationFile =
            workspace + "/elevations/tile_" +
            std::to_string(tileIndex) +
            "_elevations.json";

        TerrainData terrain =
            loadTerrainData(elevationFile);

        tileElevations[tileIndex] = terrain.tileCenterElevation;

        CoordinateConverter converter(
            tile.centerLat,
            tile.centerLon);

        MeshBuilder mesh;
        gCurrentTileIndex = static_cast<int>(tileIndex);

        for (int buildingIndex : tile.buildingIndices)
        {
            const Building &b = buildings[buildingIndex];

            std::vector<Point2D> polygon;

            for (long long nodeId : b.nodeIds)
            {
                auto it = nodes.find(nodeId);

                if (it == nodes.end())
                    continue;

                Point2D pt = converter.toLocal(
                    it->second.lat,
                    it->second.lon);

                polygon.push_back(pt);
            }

            if (polygon.size() < 3)
                continue;

            double h = 10.0;

            if (b.height > 0)
                h = b.height;
            else if (b.levels > 0)
                h = b.levels * 3.0;

            if (b.id == 1435819526)
            {
                std::cout << "\n===== TEST BUILDING =====" << std::endl;
                std::cout << "OSM ID: " << b.id << std::endl;
                std::cout << "Levels: " << b.levels << std::endl;
                std::cout << "Final height: " << h << " m" << std::endl;

                if (!b.nodeIds.empty())
                {
                    auto it = nodes.find(b.nodeIds[0]);
                    if (it != nodes.end())
                    {
                        std::cout << std::fixed << std::setprecision(8);
                        std::cout << "Latitude:  " << it->second.lat << std::endl;
                        std::cout << "Longitude: " << it->second.lon << std::endl;
                    }
                }

                std::cout << "=========================\n"
                          << std::endl;
            }

            double buildingTerrain = terrain.tileCenterElevation;

            auto e = terrain.buildingElevations.find(b.id);

            if (e != terrain.buildingElevations.end())
                buildingTerrain = e->second;

            double shiftedTerrain =
                buildingTerrain -
                terrain.tileCenterElevation;

            mesh.appendExtrudedBuilding(
                polygon,
                h,
                shiftedTerrain);
        }

        if (mesh.getVertices().empty())
            continue;

        // -----------------------------
        // GLB
        // -----------------------------

        GLTFWriter gltfWriter;

        std::string glbFile =
            workspace + "/glb/tile_" +
            std::to_string(tileIndex) +
            ".glb";

        if (!gltfWriter.writeGLB(mesh, glbFile))
        {
            std::cout
                << "Failed GLB: "
                << glbFile
                << std::endl;

            continue;
        }

        // -----------------------------
        // B3DM
        // -----------------------------

        B3DMWriter b3dmWriter;

        std::string b3dmFile =
            workspace + "/b3dm/tile_" +
            std::to_string(tileIndex) +
            ".b3dm";

        if (!b3dmWriter.writeB3DM(glbFile, b3dmFile))
        {
            std::cout
                << "Failed B3DM: "
                << b3dmFile
                << std::endl;

            continue;
        }
    }

    std::cout
        << "Total assigned buildings: "
        << totalAssigned
        << std::endl;

    TilesetWriter tilesetWriter;

    tilesetWriter.writeTileset(
        tiles,
        tileElevations,
        workspace + "/tileset.json");

    return 0;
}

void option2_GenerateTerrainInput()
{
    std::cout << "\n==================================================\n";
    std::cout << "OPTION 2 : Generate Terrain Input JSON Only\n";
    std::cout << "==================================================\n";

    std::string osmFile = chooseOSMFile();
    std::string workspace = "../output/" + getWorkspaceName(osmFile);

    fs::create_directories(workspace + "/terrain_input");

    std::cout << "\nWorkspace: " << workspace << std::endl;

    bool hasTerrain = false;

    for (const auto &entry : fs::directory_iterator(workspace + "/terrain_input"))
    {
        if (entry.path().extension() == ".json")
        {
            hasTerrain = true;
            break;
        }
    }

    if (hasTerrain)
    {
        std::cout << "\nTerrain input files already exist.\n\n";
        std::cout << "Choose an action:\n";
        std::cout << "1. Reuse existing terrain input\n";
        std::cout << "2. Regenerate all terrain input files\n";
        std::cout << "3. Regenerate missing files only\n";
        std::cout << "4. Cancel\n\n";

        int action;
        std::cout << "Choice: ";
        std::cin >> action;

        if (action == 1)
        {
            std::cout << "Using existing terrain input files.\n";
            return;
        }
        else if (action == 4)
        {
            return;
        }
        else if (action == 2)
        {
            for (const auto &entry : fs::directory_iterator(workspace + "/terrain_input"))
            {
                fs::remove(entry.path());
            }
        }
    }

    OsmReader reader;

    if (!reader.load(osmFile))
    {
        std::cout << "Cannot open OSM file\n";
        return;
    }

    const auto &nodes = reader.getNodes();
    const auto &buildings = reader.getBuildings();

    TileBuilder tileBuilder;
    auto tiles = tileBuilder.buildTiles(buildings, nodes, 250.0);

    size_t generated = 0;

    for (size_t tileIndex = 0; tileIndex < tiles.size(); ++tileIndex)
    {
        std::string terrainFile =
            workspace + "/terrain_input/tile_" +
            std::to_string(tileIndex) +
            "_terrain_input.json";

        if (fs::exists(terrainFile))
            continue;

        writeTileTerrainInput(
            tiles[tileIndex],
            buildings,
            nodes,
            terrainFile);

        generated++;
    }

    std::cout << "\nTerrain input JSON files generated: "
              << generated
              << std::endl;
}

void option3_GenerateElevation()
{
    std::string osmFile = chooseOSMFile();
    std::string workspace = "../output/" + getWorkspaceName(osmFile);

    if (!fs::exists(workspace + "/terrain_input"))
    {
        std::cout << "\\nTerrain input not found.\\n";
        std::cout << "1. Generate terrain input\\n";
        std::cout << "2. Cancel\\n";

        int c;
        std::cin >> c;

        if (c == 2)
            return;

        option2_GenerateTerrainInput();
    }

    bool hasElevations =
        fs::exists(workspace + "/elevations") &&
        !fs::is_empty(workspace + "/elevations");

    if (hasElevations)
    {
        std::cout << "\\nElevation data found.\\n";
        std::cout << "1. Reuse existing elevations\\n";
        std::cout << "2. Regenerate all elevations\\n";
        std::cout << "3. Regenerate missing elevations\\n";
        std::cout << "4. Cancel\\n";

        int c;
        std::cin >> c;

        if (c == 1)
        {
            std::cout << "Using existing elevations.\\n";
            return;
        }

        if (c == 4)
            return;

        // For now, options 2 and 3 both rerun sampling
        // (we will optimize missing-only later if needed)
    }

    std::string command =
        "node ../elevations/sampleTerrain.js \"" +
        workspace +
        "\"";

    std::cout << "Sampling terrain elevations...\\n";

    int result = system(command.c_str());

    if (result != 0)
    {
        std::cout << "Elevation generation failed.\\n";
        return;
    }

    std::cout << "Elevation JSON files generated successfully.\\n";
}

void option4_GenerateGLB()
{
    std::cout << "\n==================================================\n";
    std::cout << "OPTION 4 : Generate GLB Models Only\n";
    std::cout << "==================================================\n";

    std::string osmFile = chooseOSMFile();
    std::string workspace = "../output/" + getWorkspaceName(osmFile);

    // Required folders
    fs::create_directories(workspace + "/terrain_input");
    fs::create_directories(workspace + "/elevations");
    fs::create_directories(workspace + "/glb");

    // Terrain input must exist
    if (!fs::exists(workspace + "/terrain_input") ||
        fs::is_empty(workspace + "/terrain_input"))
    {
        std::cout << "\nTerrain input not found.\n";
        std::cout << "1. Generate terrain input\n";
        std::cout << "2. Cancel\n";

        int c;
        std::cin >> c;

        if (c == 2)
            return;

        option2_GenerateTerrainInput();
    }

    // Elevation data must exist
    if (!fs::exists(workspace + "/elevations") ||
        fs::is_empty(workspace + "/elevations"))
    {
        std::cout << "\nElevation data not found.\n";
        std::cout << "1. Generate elevations\n";
        std::cout << "2. Cancel\n";

        int c;
        std::cin >> c;

        if (c == 2)
            return;

        option3_GenerateElevation();
    }

    bool hasGLB =
        fs::exists(workspace + "/glb") &&
        !fs::is_empty(workspace + "/glb");

    int mode = 3; // default = regenerate missing

    if (hasGLB)
    {
        std::cout << "\nGLB models already exist.\n\n";
        std::cout << "Choose an action:\n";
        std::cout << "1. Reuse existing GLB models\n";
        std::cout << "2. Regenerate all GLB models\n";
        std::cout << "3. Regenerate missing GLB models\n";
        std::cout << "4. Cancel\n\n";

        std::cout << "Choice: ";
        std::cin >> mode;

        if (mode == 1)
        {
            std::cout << "Using existing GLB models.\n";
            return;
        }

        if (mode == 4)
            return;

        if (mode == 2)
        {
            for (const auto &entry : fs::directory_iterator(workspace + "/glb"))
            {
                fs::remove(entry.path());
            }
        }
    }

    OsmReader reader;

    if (!reader.load(osmFile))
    {
        std::cout << "Cannot open OSM file\n";
        return;
    }

    const auto &nodes = reader.getNodes();
    const auto &buildings = reader.getBuildings();

    TileBuilder tileBuilder;
    auto tiles = tileBuilder.buildTiles(buildings, nodes, 250.0);

    size_t generated = 0;

    for (size_t tileIndex = 0; tileIndex < tiles.size(); ++tileIndex)
    {
        std::string glbFile =
            workspace + "/glb/tile_" +
            std::to_string(tileIndex) +
            ".glb";

        if (mode == 3 && fs::exists(glbFile))
            continue;

        std::string elevationFile =
            workspace + "/elevations/tile_" +
            std::to_string(tileIndex) +
            "_elevations.json";

        TerrainData terrain = loadTerrainData(elevationFile);

        CoordinateConverter converter(
            tiles[tileIndex].centerLat,
            tiles[tileIndex].centerLon);

        MeshBuilder mesh;
        gCurrentTileIndex = static_cast<int>(tileIndex);

        for (int buildingIndex : tiles[tileIndex].buildingIndices)
        {
            const Building &b = buildings[buildingIndex];

            std::vector<Point2D> polygon;

            for (long long nodeId : b.nodeIds)
            {
                auto it = nodes.find(nodeId);

                if (it == nodes.end())
                    continue;

                polygon.push_back(
                    converter.toLocal(
                        it->second.lat,
                        it->second.lon));
            }

            if (polygon.size() < 3)
                continue;

            double h = 10.0;

            if (b.height > 0)
                h = b.height;
            else if (b.levels > 0)
                h = b.levels * 3.0;

            double buildingTerrain = terrain.tileCenterElevation;

            auto e = terrain.buildingElevations.find(b.id);

            if (e != terrain.buildingElevations.end())
                buildingTerrain = e->second;

            double shiftedTerrain =
                buildingTerrain -
                terrain.tileCenterElevation;

            mesh.appendExtrudedBuilding(
                polygon,
                h,
                shiftedTerrain);
        }

        if (mesh.getVertices().empty())
            continue;

        GLTFWriter writer;

        if (writer.writeGLB(mesh, glbFile))
            generated++;
    }

    std::cout << "\nGLB models generated: "
              << generated
              << std::endl;
}

void option5_GenerateB3DM()
{
    std::cout << "\n==================================================\n";
    std::cout << "OPTION 5 : Convert GLB Models to B3DM\n";
    std::cout << "==================================================\n";

    std::string osmFile = chooseOSMFile();
    std::string workspace = "../output/" + getWorkspaceName(osmFile);

    fs::create_directories(workspace + "/glb");
    fs::create_directories(workspace + "/b3dm");

    // GLB files must exist
    if (!fs::exists(workspace + "/glb") ||
        fs::is_empty(workspace + "/glb"))
    {
        std::cout << "\nGLB models not found.\n";
        std::cout << "1. Generate GLB models\n";
        std::cout << "2. Cancel\n";

        int c;
        std::cin >> c;

        if (c == 2)
            return;

        option4_GenerateGLB();
    }

    bool hasB3DM =
        fs::exists(workspace + "/b3dm") &&
        !fs::is_empty(workspace + "/b3dm");

    int mode = 3; // default = regenerate missing

    if (hasB3DM)
    {
        std::cout << "\nB3DM models already exist.\n\n";
        std::cout << "Choose an action:\n";
        std::cout << "1. Reuse existing B3DM models\n";
        std::cout << "2. Regenerate all B3DM models\n";
        std::cout << "3. Regenerate missing B3DM models\n";
        std::cout << "4. Cancel\n\n";

        std::cout << "Choice: ";
        std::cin >> mode;

        if (mode == 1)
        {
            std::cout << "Using existing B3DM models.\n";
            return;
        }

        if (mode == 4)
            return;

        if (mode == 2)
        {
            for (const auto &entry : fs::directory_iterator(workspace + "/b3dm"))
            {
                fs::remove(entry.path());
            }
        }
    }

    B3DMWriter writer;
    size_t generated = 0;

    for (const auto &entry : fs::directory_iterator(workspace + "/glb"))
    {
        if (entry.path().extension() != ".glb")
            continue;

        std::string glbFile = entry.path().string();
        std::string b3dmFile =
            workspace + "/b3dm/" +
            entry.path().stem().string() +
            ".b3dm";

        if (mode == 3 && fs::exists(b3dmFile))
            continue;

        if (writer.writeB3DM(glbFile, b3dmFile))
            generated++;
    }

    // Build tileset.json
    OsmReader reader;

    if (!reader.load(osmFile))
    {
        std::cout << "Cannot open OSM file\n";
        return;
    }

    const auto &nodes = reader.getNodes();
    const auto &buildings = reader.getBuildings();

    TileBuilder tileBuilder;
    auto tiles = tileBuilder.buildTiles(buildings, nodes, 250.0);

    std::vector<double> tileElevations(tiles.size(), 0.0);

    for (size_t i = 0; i < tiles.size(); ++i)
    {
        std::string elevationFile =
            workspace + "/elevations/tile_" +
            std::to_string(i) +
            "_elevations.json";

        TerrainData terrain = loadTerrainData(elevationFile);
        tileElevations[i] = terrain.tileCenterElevation;
    }

    TilesetWriter tilesetWriter;

    tilesetWriter.writeTileset(
        tiles,
        tileElevations,
        workspace + "/tileset.json");

    std::cout << "\nB3DM files generated: "
              << generated
              << std::endl;

    std::cout << "tileset.json generated successfully.\n";
}

void option6_ExternalGLBTo3DTiles()
{
    std::cout
        << "\n==================================================\n"
        << "OPTION 6 : External GLB -> 3D Tiles\n"
        << "==================================================\n";

    // --------------------------------------------------
    // STEP 1: Choose GLB
    // --------------------------------------------------

    std::string glbFile = chooseExternalGLB();

    if (glbFile.empty())
        return;

    // --------------------------------------------------
    // STEP 2: Get model name
    // Example:
    //
    // ../data/glbs/radar.glb
    //
    // modelName = radar
    // --------------------------------------------------

    fs::path glbPath(glbFile);

    std::string modelName =
        glbPath.stem().string();

    std::cout
        << "\nSelected model: "
        << glbPath.filename().string()
        << "\n";

    // --------------------------------------------------
    // STEP 3: Enter geographic position
    // --------------------------------------------------

    double latitude;
    double longitude;

    std::cout
        << "\nEnter latitude: ";

    std::cin >> latitude;

    std::cout
        << "Enter longitude: ";

    std::cin >> longitude;

    // --------------------------------------------------
    // STEP 4: Automatically find terrain elevation
    // --------------------------------------------------

    std::cout
        << "\nFinding terrain elevation automatically...\n";

    std::string elevationFile =
        "../output/" + modelName + "_terrain.json";

    std::string terrainCommand =
        "node ../elevations/sampleExternalGLB.js " + std::to_string(latitude) + " " + std::to_string(longitude) + " > \"" + elevationFile + "\"";

    int terrainResult =
        system(terrainCommand.c_str());

    if (terrainResult != 0)
    {
        std::cout
            << "\nERROR: Terrain sampling failed.\n";

        return;
    }

    // --------------------------------------------------
    // STEP 5: Read elevation from generated file
    // --------------------------------------------------

    std::ifstream terrainInput(elevationFile);

    if (!terrainInput.is_open())
    {
        std::cout
            << "\nERROR: Could not read terrain result.\n";

        return;
    }

    std::stringstream terrainBuffer;

    terrainBuffer
        << terrainInput.rdbuf();

    std::string terrainText =
        terrainBuffer.str();

    terrainInput.close();

    // --------------------------------------------------
    // Find:
    //
    // Terrain elevation: 607.90 m
    // --------------------------------------------------

    std::regex elevationRegex(
        R"(Terrain elevation:\s*([-0-9.]+))");

    std::smatch elevationMatch;

    if (!std::regex_search(
            terrainText,
            elevationMatch,
            elevationRegex))
    {
        std::cout
            << "\nERROR: Could not find elevation "
               "in terrain sampler output.\n";

        std::cout
            << "\nTerrain sampler output:\n"
            << terrainText
            << "\n";

        return;
    }

    double elevation =
        std::stod(elevationMatch[1]);

    std::cout
        << "\nAutomatically detected elevation: "
        << elevation
        << " m\n";

    // --------------------------------------------------
    // Remove temporary terrain output
    // --------------------------------------------------

    fs::remove(elevationFile);

    // --------------------------------------------------
    // STEP 6: Create output directory
    //
    // Example:
    //
    // radar.glb
    //
    // becomes:
    //
    // ../output/radar/
    // --------------------------------------------------

    const std::string outputDirectory =
        "../output/" + modelName;

    fs::create_directories(
        outputDirectory);

    std::cout
        << "\nOutput directory:\n"
        << outputDirectory
        << "\n";

    // --------------------------------------------------
    // STEP 7: Convert GLB -> B3DM + tileset.json
    // --------------------------------------------------

    ExternalTilesetWriter writer;

    if (!writer.createTilesetFromGLB(
            glbFile,
            outputDirectory,
            modelName,
            latitude,
            longitude,
            elevation))
    {
        std::cout
            << "\nExternal GLB conversion failed.\n";

        return;
    }

    // --------------------------------------------------
    // STEP 8: Success
    // --------------------------------------------------

    std::cout
        << "\n========================================\n"
        << "External model successfully converted!\n"
        << "========================================\n";

    std::cout
        << "Model     : "
        << modelName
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
        << "Output    : "
        << outputDirectory
        << "\n";
}
void option7_AddExternalGLBToExistingTileset()
{
    std::cout
        << "\n==================================================\n"
        << "OPTION 7 : Add External GLB -> Existing Tileset\n"
        << "==================================================\n";

    // --------------------------------------------------
    // STEP 1: Choose existing workspace
    // --------------------------------------------------

    std::string workspace =
        chooseExistingWorkspace();

    if (workspace.empty())
        return;

    // --------------------------------------------------
    // STEP 2: Choose external GLB
    // --------------------------------------------------

    std::string glbFile =
        chooseExternalGLB();

    if (glbFile.empty())
        return;

    fs::path glbPath(glbFile);

    std::string modelName =
        glbPath.stem().string();

    std::cout
        << "\nSelected external model: "
        << glbPath.filename().string()
        << "\n";

    // --------------------------------------------------
    // STEP 3: Check existing tileset
    // --------------------------------------------------

    std::string existingTileset =
        workspace + "/tileset.json";

    if (!fs::exists(existingTileset))
    {
        std::cout
            << "\nERROR: Existing tileset.json not found:\n"
            << existingTileset
            << "\n";

        return;
    }

    std::cout
        << "\nExisting tileset found:\n"
        << existingTileset
        << "\n";

    // --------------------------------------------------
    // STEP 4: Enter geographic position
    // --------------------------------------------------

    double latitude;
    double longitude;

    std::cout
        << "\nEnter latitude: ";

    std::cin >> latitude;

    std::cout
        << "Enter longitude: ";

    std::cin >> longitude;

    // --------------------------------------------------
    // STEP 5: Automatically find terrain elevation
    // --------------------------------------------------

    std::cout
        << "\nFinding terrain elevation automatically...\n";

    std::string elevationFile =
        "../output/" +
        modelName +
        "_terrain.json";

    std::string terrainCommand =
        "node ../elevations/sampleExternalGLB.js " +
        std::to_string(latitude) +
        " " +
        std::to_string(longitude) +
        " > \"" +
        elevationFile +
        "\"";

    int terrainResult =
        system(terrainCommand.c_str());

    if (terrainResult != 0)
    {
        std::cout
            << "\nERROR: Terrain sampling failed.\n";

        return;
    }

    // --------------------------------------------------
    // STEP 6: Read elevation
    // --------------------------------------------------

    std::ifstream terrainInput(
        elevationFile);

    if (!terrainInput.is_open())
    {
        std::cout
            << "\nERROR: Could not read terrain result.\n";

        return;
    }

    std::stringstream terrainBuffer;

    terrainBuffer
        << terrainInput.rdbuf();

    std::string terrainText =
        terrainBuffer.str();

    terrainInput.close();

    // --------------------------------------------------
    // Find:
    //
    // Terrain elevation: 607.90 m
    // --------------------------------------------------

    std::regex elevationRegex(
        R"(Terrain elevation:\s*([-0-9.]+))");

    std::smatch elevationMatch;

    if (!std::regex_search(
            terrainText,
            elevationMatch,
            elevationRegex))
    {
        std::cout
            << "\nERROR: Could not find elevation "
               "in terrain sampler output.\n";

        std::cout
            << "\nTerrain sampler output:\n"
            << terrainText
            << "\n";

        return;
    }

    double elevation =
        std::stod(elevationMatch[1]);

    std::cout
        << "\nAutomatically detected elevation: "
        << elevation
        << " m\n";

    // --------------------------------------------------
    // Remove temporary terrain output
    // --------------------------------------------------

    fs::remove(elevationFile);

    // --------------------------------------------------
    // STEP 7: Show selection
    // --------------------------------------------------

    std::cout
        << "\n========================================\n"
        << "OPTION 7 SELECTION COMPLETE\n"
        << "========================================\n";

    std::cout
        << "Workspace : "
        << workspace
        << "\n";

    std::cout
        << "Tileset   : "
        << existingTileset
        << "\n";

    std::cout
        << "GLB       : "
        << glbFile
        << "\n";

    std::cout
        << "Model     : "
        << modelName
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
        << "========================================\n";

    // --------------------------------------------------
    // STEP 8: GLB -> B3DM -> Existing Tileset
    // --------------------------------------------------

    std::cout
        << "\nAdding external model to existing tileset...\n";

    TilesetMerger merger;

    bool success =
        merger.addExternalGLB(
            existingTileset,
            glbFile,
            modelName,
            latitude,
            longitude,
            elevation);

    // --------------------------------------------------
    // STEP 9: Result
    // --------------------------------------------------

    if (!success)
    {
        std::cout
            << "\n========================================\n"
            << "OPTION 7 FAILED\n"
            << "========================================\n";

        return;
    }

    std::cout
        << "\n========================================\n"
        << "OPTION 7 COMPLETED SUCCESSFULLY\n"
        << "========================================\n";

    std::cout
        << "External model: "
        << modelName
        << "\n";

    std::cout
        << "B3DM added to:\n"
        << workspace
        << "/b3dm/"
        << modelName
        << ".b3dm\n";

    std::cout
        << "Existing tileset updated:\n"
        << existingTileset
        << "\n";

    std::cout
        << "========================================\n";
}



int main()
{
    while (true)
    {
        std::cout << "\n========================================\n";
        std::cout << "OSM TO 3D TILES OFFLINE PIPELINE\n";
        std::cout << "========================================\n";
        std::cout << "1. Convert OSM to complete 3D Tiles\n";
        std::cout << "2. Generate terrain input JSON only\n";
        std::cout << "3. Generate elevation JSON only\n";
        std::cout << "4. Generate GLB models only\n";
        std::cout << "5. Convert GLB models to B3DM\n";

        std::cout
            << "6. External GLB -> 3D Tiles\n";

        std::cout
            << "7. Add External GLB -> Existing Tileset\n";

        std::cout << "8. Exit\n\n";

        int choice;
        std::cout << "Enter choice: ";
        std::cin >> choice;

        switch (choice)
        {
        case 1:
            option1_CompletePipeline();
            break;

        case 2:
            option2_GenerateTerrainInput();
            break;

        case 3:
            option3_GenerateElevation();
            break;

        case 4:
            option4_GenerateGLB();
            break;

        case 5:
            option5_GenerateB3DM();
            break;

        case 6:
            option6_ExternalGLBTo3DTiles();
            break;
        case 7:
            option7_AddExternalGLBToExistingTileset();
            break;

        case 8:
            return 0;

        default:
            std::cout << "Invalid choice.\n";
        }
    }
}