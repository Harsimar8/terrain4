import * as Cesium from "cesium";


// --------------------------------------------------
// Cesium ion access token
// --------------------------------------------------

Cesium.Ion.defaultAccessToken =
  "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJqdGkiOiIyNDZmY2UwNi0yZDc0LTRlMDYtODI5NC04MzBmMWM3NzdlNDciLCJpZCI6NDQyMjYxLCJzdWIiOiJIYXJzaW1hcjA4IiwiaXNzIjoiaHR0cHM6Ly9hcGkuY2VzaXVtLmNvbSIsImF1ZCI6IlVudGl0bGVkIiwiaWF0IjoxNzgyNzY2NDk4fQ.OxFO8YZ1QuoUOdpW0R-yAtg9K-UFsZA8MwfvFeYxLOI";


// --------------------------------------------------
// Read latitude and longitude from command line
// --------------------------------------------------

const latitude = Number(process.argv[2]);
const longitude = Number(process.argv[3]);


// --------------------------------------------------
// Validate input
// --------------------------------------------------

if (
  !Number.isFinite(latitude) ||
  !Number.isFinite(longitude)
) {
  console.error(
    "Usage: node sampleExternalGLB.js <latitude> <longitude>"
  );

  process.exit(1);
}


console.log("");
console.log("========================================");
console.log("     EXTERNAL GLB TERRAIN SAMPLER");
console.log("========================================");

console.log(
  `Latitude : ${latitude}`
);

console.log(
  `Longitude: ${longitude}`
);

console.log("");
console.log("Finding terrain elevation...");


// --------------------------------------------------
// Get Cesium World Terrain
// --------------------------------------------------

async function sampleElevation() {

  const terrain =
    await Cesium.createWorldTerrainAsync();


  // ------------------------------------------------
  // Create one terrain position
  // ------------------------------------------------

  const position =
    Cesium.Cartographic.fromDegrees(
      longitude,
      latitude
    );


  // ------------------------------------------------
  // Sample terrain
  // ------------------------------------------------

  const updated =
    await Cesium.sampleTerrainMostDetailed(
      terrain,
      [position]
    );


  // ------------------------------------------------
  // Get elevation
  // ------------------------------------------------

  const elevation =
    updated[0].height;


  // ------------------------------------------------
  // Print result
  // ------------------------------------------------

  console.log("");
  console.log(
    `Terrain elevation: ${elevation.toFixed(2)} m`
  );

  console.log("");
  console.log("Terrain sampling complete.");
  console.log("");
}


// --------------------------------------------------
// Run
// --------------------------------------------------

sampleElevation()
  .catch(error => {

    console.error(
      "Terrain sampling failed:"
    );

    console.error(error);

    process.exit(1);

  });