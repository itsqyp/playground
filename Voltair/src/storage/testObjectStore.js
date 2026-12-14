const fs = require("fs/promises");
const path = require("path");

const {
  putObject,
  getObject,
  getMetadata,
  listObjects,
  deleteObject,
} = require("./objectStore");

const { compress, decompress } = require("../compression/compressor");

async function main() {
  const file1 = await fs.readFile(
    path.join(__dirname, "../../sample1.txt"),
    "utf8",
  );

  const file2 = await fs.readFile(
    path.join(__dirname, "../../sample2.txt"),
    "utf8",
  );

  const originalText = file1 + file2;
  const compressedBuffer = compress(originalText);

  // 1. Store object.
  console.log("\n--- PUT OBJECT ---");

  const metadata = await putObject({
    bucket: "voltair-results",
    data: compressedBuffer,
    filename: "combined-result.deflate",
    contentType: "application/octet-stream",
  });

  console.log(metadata);

  // 2. Retrieve binary object.
  console.log("\n--- GET OBJECT ---");

  const retrievedBuffer = await getObject("voltair-results", metadata.objectId);

  const restoredText = decompress(retrievedBuffer);

  console.log("Restored:", restoredText);
  console.log("Matches original:", restoredText === originalText);
  console.log("Binary identical:", compressedBuffer.equals(retrievedBuffer));

  // 3. Retrieve metadata.
  console.log("\n--- GET METADATA ---");

  const storedMetadata = await getMetadata(
    "voltair-results",
    metadata.objectId,
  );

  console.log(storedMetadata);

  // 4. List bucket objects.
  console.log("\n--- LIST OBJECTS ---");

  const objects = await listObjects("voltair-results");

  console.log("Object count:", objects.length);
  console.log(objects);

  // 5. Delete object.
  console.log("\n--- DELETE OBJECT ---");

  const deletion = await deleteObject("voltair-results", metadata.objectId);

  console.log(deletion);

  // 6. Verify deletion.
  console.log("\n--- VERIFY DELETION ---");

  const remainingObjects = await listObjects("voltair-results");

  console.log("Remaining objects:", remainingObjects.length);
}

main().catch(console.error);
