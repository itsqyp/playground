const fs = require("node:fs/promises");

const Trie = require("./structures/Trie");
const { compress, decompress } = require("./compression/compressor");

async function main() {
  try {
    // 1. Read input files
    const file1 = await fs.readFile("sample1.txt", "utf8");
    const file2 = await fs.readFile("sample2.txt", "utf8");

    console.log("\n========== VOLTAIR ==========\n");

    console.log("File 1:", file1);
    console.log("File 2:", file2);

    // 2. Combine the text
    const combinedText = file1 + file2;

    console.log("\nCombined text:", combinedText);

    // 3. Store combined text in Trie
    const trie = new Trie();

    trie.insert(combinedText);

    console.log("\n========== TRIE ==========\n");

    console.log("Text stored successfully:", trie.search(combinedText));

    console.log("Prefix 'abbb':", trie.startsWith("abbb"));

    // 4. Compress the text
    const compressedData = compress(combinedText);

    console.log("\n========== COMPRESSION ==========\n");

    console.log(
      "Original size:",
      Buffer.byteLength(combinedText, "utf8"),
      "bytes",
    );
    console.log("Compressed size:", compressedData.length, "bytes");

    console.log("Compressed buffer:", compressedData);

    // 5. Decompress and verify
    const restoredText = decompress(compressedData);

    console.log("\n========== VERIFICATION ==========\n");

    console.log("Restored text:", restoredText);

    console.log(
      "Data integrity:",
      restoredText === combinedText ? "PASSED" : "FAILED",
    );

    console.log("\n========== END ==========\n");
  } catch (error) {
    console.error("Voltair error:", error.message);
    process.exitCode = 1;
  }
}

main();
