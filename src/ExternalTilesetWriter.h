#pragma once

#include <string>

class ExternalTilesetWriter
{
public:

    bool createTilesetFromGLB(
        const std::string& glbFile,
        const std::string& outputDirectory,
        const std::string& modelName,
        double latitude,
        double longitude,
        double elevation
    );

private:

    bool writeTileset(
        const std::string& b3dmFileName,
        const std::string& outputTileset,
        double latitude,
        double longitude,
        double elevation
    );
};