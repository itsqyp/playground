const fs = require("node:fs/promises");
const path = require("node:path");
const { Worker } = require("node:worker_threads");
const zlib = require("node:zlib");

const MemoryPool = require("./memory/MemoryPool");

function runWorker(task, text, resources) {
  return new Promise((resolve, reject) => {
    const worker = new Worker(path.join(__dirname, "workers", "processor.js"), {
      workerData: {
        task,
        text,
        ...resources,
      },
    });

    let receivedMessage = false;

    worker.once("message", (message) => {
      receivedMessage = true;

      if (message.error) {
        reject(new Error(message.error));
      } else {
        resolve(message);
      }
    });

    worker.once("error", reject);

    worker.once("exit", (code) => {
      if (code !== 0) {
        reject(new Error(`Worker stopped with exit code ${code}`));
      } else if (!receivedMessage) {
        reject(new Error("Worker exited without returning a result"));
      }
    });
  });
}

async function main() {
  try {
    const file1 = await fs.readFile(
      path.join(__dirname, "../sample1.txt"),
      "utf8",
    );

    const file2 = await fs.readFile(
      path.join(__dirname, "../sample2.txt"),
      "utf8",
    );

    const combinedText = file1 + file2;

    // Preallocate shared memory
    const memoryPool = new MemoryPool();

    const resources = memoryPool.getSharedResources();

    // Execute both tasks concurrently
    const [trieMessage, compressionMessage] = await Promise.all([
      runWorker("trie", combinedText, resources),
      runWorker("compression", combinedText, resources),
    ]);

    // Read and release memory slots
    const trieBuffer = memoryPool.readAndRelease(trieMessage.slot);

    const compressedBuffer = memoryPool.readAndRelease(compressionMessage.slot);

    // Restore Trie result
    const trieResult = JSON.parse(trieBuffer.toString("utf8"));

    // Verify compression
    const restoredText = zlib.inflateSync(compressedBuffer).toString("utf8");

    const integrityPassed = restoredText === combinedText;

    // Final console output
    console.log("\n========== VOLTAIR PHASE 2 ==========\n");

    console.log("Combined text:", combinedText);

    console.log("\n--- Worker Threads ---");

    console.log("Trie worker:", trieResult.search ? "COMPLETED" : "FAILED");
    console.log(
      "Compression worker:",
      integrityPassed ? "COMPLETED" : "FAILED",
    );

    console.log("\n--- Trie Results ---");

    console.log("Text found:", trieResult.search);
    console.log("Prefix found:", trieResult.prefix);

    console.log("\n--- Memory Pool ---");

    console.log(
      "Allocated data memory:",
      resources.slotCount * resources.slotSize,
      "bytes",
    );
    console.log("Trie result slot:", trieMessage.slot);
    console.log("Compression result slot:", compressionMessage.slot);

    console.log("Trie result bytes:", trieMessage.length);
    console.log("Compressed result bytes:", compressionMessage.length);

    console.log("\n--- Compression ---");

    console.log("Original text:", combinedText);
    console.log("Restored text:", restoredText);
    console.log("Integrity:", integrityPassed ? "PASSED" : "FAILED");

    console.log("\n--- Synchronization ---");

    console.log("Mutex:", "ENABLED");
    console.log("Shared memory:", "ENABLED");
    console.log("Workers:", "COMPLETED");

    console.log("\n========== END ==========\n");

    if (!integrityPassed || !trieResult.search) {
      process.exitCode = 1;
    }
  } catch (error) {
    console.error("Voltair error:", error.message);
    process.exitCode = 1;
  }
}

main();
