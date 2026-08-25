#pragma once

#include <string>

class TilesetMerger
{
public:

    bool addExternalGLB(
        const std::string& existingTileset,
        const std::string& glbFile,
        const std::string& modelName,
        double latitude,
        double longitude,
        double elevation
    );

private:

    bool addB3DMToTileset(
        const std::string& existingTileset,
        const std::string& b3dmFileName,
        double latitude,
        double longitude,
        double elevation
    );
};