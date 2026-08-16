import * as Cesium from "cesium";

Cesium.Ion.defaultAccessToken =
  "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJqdGkiOiIyNDZmY2UwNi0yZDc0LTRlMDYtODI5NC04MzBmMWM3NzdlNDciLCJpZCI6NDQyMjYxLCJzdWIiOiJIYXJzaW1hcjA4IiwiaXNzIjoiaHR0cHM6Ly9hcGkuY2VzaXVtLmNvbSIsImF1ZCI6IlVudGl0bGVkIiwiaWF0IjoxNzgyNzY2NDk4fQ.OxFO8YZ1QuoUOdpW0R-yAtg9K-UFsZA8MwfvFeYxLOI";

const lat = Number(process.argv[2]);
const lon = Number(process.argv[3]);

if (!Number.isFinite(lat) || !Number.isFinite(lon)) {
    console.error("Invalid latitude or longitude.");
    process.exit(1);
}

async function main()
{
    console.log("Sampling terrain...");
    console.log("Latitude :", lat);
    console.log("Longitude:", lon);

    const terrain =
        await Cesium.createWorldTerrainAsync();

    const positions = [
        Cesium.Cartographic.fromDegrees(
            lon,
            lat
        )
    ];

    const updated =
        await Cesium.sampleTerrainMostDetailed(
            terrain,
            positions
        );

    const elevation = updated[0].height;

    if (!Number.isFinite(elevation))
    {
        console.error(
            "Could not determine terrain elevation."
        );

        process.exit(1);
    }

    console.log(
        `Terrain elevation: ${elevation.toFixed(3)} m`
    );

    // IMPORTANT:
    // Last line is machine-readable output
    console.log(`ELEVATION=${elevation}`);
}

main().catch(error =>
{
    console.error(error);
    process.exit(1);
});