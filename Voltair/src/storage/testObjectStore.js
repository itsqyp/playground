const fs = require("fs/promises");
const path = require("path");

const { putObject, getObject } = require("./objectStore");

const { compress, decompress } = require("../compression/compressor");

async function main() {
  // Read the original input files.
  const file1 = await fs.readFile(
    path.join(__dirname, "../../sample1.txt"),
    "utf8",
  );

  const file2 = await fs.readFile(
    path.join(__dirname, "../../sample2.txt"),
    "utf8",
  );

  const originalText = file1 + file2;

  // Compress using Voltair's existing compression module.
  const compressedBuffer = compress(originalText);

  console.log("--- Original Data ---");
  console.log(originalText);

  console.log("\nOriginal size:", Buffer.byteLength(originalText));
  console.log("Compressed size:", compressedBuffer.length);

  // Store the compressed Buffer.
  const metadata = await putObject({
    bucket: "voltair-results",
    data: compressedBuffer,
    filename: "combined-result.deflate",
    contentType: "application/octet-stream",
  });

  console.log("\n--- Object Stored ---");
  console.log(JSON.stringify(metadata, null, 2));

  // Retrieve the stored Buffer.
  const retrievedBuffer = await getObject("voltair-results", metadata.objectId);

  console.log("\n--- Object Retrieved ---");
  console.log("Retrieved size:", retrievedBuffer.length);

  // Decompress the retrieved data.
  const restoredText = decompress(retrievedBuffer);

  console.log("\n--- Verification ---");
  console.log("Restored text:", restoredText);
  console.log("Matches original:", restoredText === originalText);
  console.log(
    "Binary data identical:",
    compressedBuffer.equals(retrievedBuffer),
  );
}

main().catch(console.error);
