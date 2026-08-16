#pragma once

#include <string>

class ExternalTilesetWriter
{
public:
    bool writeTileset(
        const std::string& b3dmFileName,
        double latitude,
        double longitude,
        double elevation,
        const std::string& outputFile
    );
};