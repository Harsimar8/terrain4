import fs from "fs";
import path from "path";

const file = process.argv[2];

if (!file) {
    console.error("Usage:");
    console.error("node inspectGLB.js <file.glb>");
    process.exit(1);
}

console.log("========================================");
console.log("        GLB POSITION DEBUGGER");
console.log("========================================");

console.log("GLB:");
console.log(file);

if (!fs.existsSync(file)) {
    console.error("ERROR: GLB does not exist.");
    process.exit(1);
}

const buffer = fs.readFileSync(file);

console.log("GLB size:", buffer.length, "bytes");


// --------------------------------------------------
// GLB HEADER
// --------------------------------------------------

const magic = buffer.toString("ascii", 0, 4);
const version = buffer.readUInt32LE(4);
const length = buffer.readUInt32LE(8);

console.log("");
console.log("GLB HEADER");
console.log("----------------------------------------");
console.log("Magic  :", magic);
console.log("Version:", version);
console.log("Length :", length);


// --------------------------------------------------
// JSON CHUNK
// --------------------------------------------------

const jsonLength = buffer.readUInt32LE(12);
const jsonType = buffer.readUInt32LE(16);

console.log("");
console.log("JSON CHUNK");
console.log("----------------------------------------");
console.log("Length:", jsonLength);
console.log("Type  :", jsonType);

const jsonStart = 20;

const jsonText = buffer
    .subarray(
        jsonStart,
        jsonStart + jsonLength
    )
    .toString("utf8");

const gltf = JSON.parse(jsonText);


// --------------------------------------------------
// NODE INFORMATION
// --------------------------------------------------

console.log("");
console.log("NODES");
console.log("----------------------------------------");

if (!gltf.nodes) {
    console.log("No nodes found.");
} else {

    gltf.nodes.forEach((node, index) => {

        console.log(`Node ${index}:`);

        console.log(
            "  name:",
            node.name ?? "(none)"
        );

        console.log(
            "  mesh:",
            node.mesh ?? "(none)"
        );

        console.log(
            "  translation:",
            node.translation ?? "[0, 0, 0]"
        );

        console.log(
            "  rotation:",
            node.rotation ?? "[0, 0, 0, 1]"
        );

        console.log(
            "  scale:",
            node.scale ?? "[1, 1, 1]"
        );
    });
}


// --------------------------------------------------
// MESH INFORMATION
// --------------------------------------------------

console.log("");
console.log("MESHES");
console.log("----------------------------------------");

if (!gltf.meshes) {

    console.log("No meshes found.");

} else {

    gltf.meshes.forEach((mesh, meshIndex) => {

        console.log(`Mesh ${meshIndex}:`);
        console.log("  name:", mesh.name ?? "(none)");

        if (!mesh.primitives) {
            return;
        }

        mesh.primitives.forEach(
            (primitive, primitiveIndex) => {

                console.log(
                    `  Primitive ${primitiveIndex}:`
                );

                console.log(
                    "    attributes:",
                    primitive.attributes
                );

                if (
                    primitive.attributes &&
                    primitive.attributes.POSITION !== undefined
                ) {

                    const accessorIndex =
                        primitive.attributes.POSITION;

                    const accessor =
                        gltf.accessors[accessorIndex];

                    console.log(
                        "    POSITION accessor:",
                        accessorIndex
                    );

                    console.log(
                        "    count:",
                        accessor.count
                    );

                    console.log(
                        "    min:",
                        accessor.min
                    );

                    console.log(
                        "    max:",
                        accessor.max
                    );
                }
            }
        );
    });
}


// --------------------------------------------------
// SCENES
// --------------------------------------------------

console.log("");
console.log("SCENES");
console.log("----------------------------------------");

if (gltf.scenes) {

    gltf.scenes.forEach(
        (scene, index) => {

            console.log(
                `Scene ${index}:`
            );

            console.log(
                "  nodes:",
                scene.nodes
            );
        }
    );
}


// --------------------------------------------------
// FINAL
// --------------------------------------------------

console.log("");
console.log("========================================");
console.log("GLB INSPECTION COMPLETE");
console.log("========================================");