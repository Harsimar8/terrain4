#pragma once

#include <string>

class TilesetMerger
{
public:

    bool addExternalB3DM(
        const std::string& tilesetFile,
        const std::string& b3dmFileName,
        double latitude,
        double longitude,
        double elevation
    );
};