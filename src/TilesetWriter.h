#pragma once

#include <string>
#include <vector>
#include "TileBuilder.h"

class TilesetWriter
{
public:

    // Existing OSM tileset writer
    bool writeTileset(
        const std::vector<Tile>& tiles,
        const std::vector<double>& tileElevations,
        const std::string& filename
    );

   
};