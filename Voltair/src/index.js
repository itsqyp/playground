const fs = require("node:fs/promises");
const path = require("node:path");
const { Worker } = require("node:worker_threads");
const zlib = require("node:zlib");

const MemoryPool = require("./memory/MemoryPool");
const calculatePort = require("./utils/portCalculator");

const startHttpServer = require("./networking/server");
const startGrpcServer = require("./networking/grpcServer");
const hashJoin = require("./data/hashJoin");

const crypto = require("crypto");
const { publishEvent } = require("./stream/producer");

const {
  validateRecords,
  validateAnalyticsResult,
} = require("./utils/validator");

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
    // 1. Read input files
    const file1 = await fs.readFile(
      path.join(__dirname, "../sample1.txt"),
      "utf8",
    );

    const file2 = await fs.readFile(
      path.join(__dirname, "../sample2.txt"),
      "utf8",
    );

    const combinedText = file1 + file2;
    // 1. Convert file contents into structured records

    const datasetA = Array.from(file1, (character, position) => ({
      character,
      position,
      source: "sample1",
    }));

    const datasetB = Array.from(file2, (character, position) => ({
      character,
      position,
      source: "sample2",
    }));

    // 2. Validate incoming datasets

    validateRecords(datasetA);
    validateRecords(datasetB);

    // 3. Perform partitioned hash join

    const dataEngineeringResult = hashJoin(datasetA, datasetB, 3);

    // 4. Validate outgoing analytics result

    validateAnalyticsResult(dataEngineeringResult);

    // 2. Create memory pool
    const memoryPool = new MemoryPool();
    const resources = memoryPool.getSharedResources();

    // 3. Run workers concurrently
    const [trieMessage, compressionMessage] = await Promise.all([
      runWorker("trie", combinedText, resources),
      runWorker("compression", combinedText, resources),
    ]);

    // 4. Retrieve shared memory results
    const trieBuffer = memoryPool.readAndRelease(trieMessage.slot);

    const compressedBuffer = memoryPool.readAndRelease(compressionMessage.slot);

    const trieResult = JSON.parse(trieBuffer.toString("utf8"));

    // 5. Verify compression
    const restoredText = zlib.inflateSync(compressedBuffer).toString("utf8");

    if (restoredText !== combinedText || !trieResult.search) {
      throw new Error("Core processing verification failed");
    }

    // 6. Calculate port
    const { asciiSum, port } = calculatePort(combinedText);

    // 7. Prepare network response
    const result = {
      combinedText,
      restoredText,
      compressedData: compressedBuffer,
      originalSize: Buffer.byteLength(combinedText, "utf8"),
      compressedSize: compressedBuffer.length,
      asciiSum,
      httpPort: port,
      dataEngineering: dataEngineeringResult,
    };

    const runId = crypto.randomUUID();

    if (process.env.ENABLE_STREAM === "true") {
      try {
        const record = await publishEvent("voltair-pipeline", {
          type: "compression.completed",
          runId,
          filename: "combined-result.deflate",
          contentType: "application/octet-stream",
          compressedData: result.compressedData.toString("base64"),
          originalSize: result.originalSize,
          compressedSize: result.compressedSize,
        });

        console.log("\n--- Voltair Stream ---");
        console.log("Published compression.completed");
        console.log("Event offset:", record.offset);
        console.log("Run ID:", runId);
      } catch (error) {
        console.error("Stream publishing failed:", error.message);
      }
    }

    // 8. Start HTTP server
    const httpServer = await startHttpServer(
      {
        combinedText: result.combinedText,
        restoredText: result.restoredText,
        originalSize: result.originalSize,
        compressedSize: result.compressedSize,
        compressedData: result.compressedData.toString("base64"),
        asciiSum: result.asciiSum,
        httpPort: result.httpPort,
        dataEngineeringResult: dataEngineeringResult,
      },
      port,
    );

    // 9. Start gRPC server
    let grpcServer;

    try {
      grpcServer = await startGrpcServer(result, 50051);
    } catch (error) {
      httpServer.close();
      throw error;
    }

    // 10. Final console output
    console.log("\n========== VOLTAIR PHASE 3 ==========\n");

    console.log("Final text:", combinedText);
    console.log("Trie verification:", trieResult.search ? "PASSED" : "FAILED");
    console.log("Compression verification:", "PASSED");

    console.log("\n--- Port Calculation ---");

    console.log("ASCII sum:", asciiSum);
    console.log("HTTP port:", port);

    console.log("\n--- Networking ---");

    console.log(`HTTP: http://127.0.0.1:${port}`);
    console.log(`HTTP result: http://127.0.0.1:${port}/result`);
    console.log("gRPC: 127.0.0.1:50051");

    console.log("\n--- Shared Memory ---");

    console.log("Trie slot released:", trieMessage.slot);
    console.log("Compression slot released:", compressionMessage.slot);

    console.log("\nVoltair is ready to accept requests.");
    console.log("Press Ctrl+C to stop.\n");

    // Graceful shutdown
    const shutdown = () => {
      console.log("\nShutting down Voltair...");

      httpServer.close();

      grpcServer.tryShutdown(() => {
        console.log("Voltair stopped.");
        process.exit(0);
      });
    };

    process.once("SIGINT", shutdown);
    process.once("SIGTERM", shutdown);
  } catch (error) {
    console.error("Voltair error:", error.message);
    process.exitCode = 1;
  }
}

main();
