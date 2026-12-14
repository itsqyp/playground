const { createConsumer } = require("../stream/consumer");
const { publishEvent } = require("../stream/producer");

const { putObject } = require("./objectStore");

const TOPIC = "voltair-pipeline";

async function handleEvent(record) {
  const event = record.event;

  // This consumer only handles compression events.
  if (event.type !== "compression.completed") {
    return;
  }

  console.log("\n--- Compression Event Received ---");
  console.log("Run ID:", event.runId);
  console.log("Source offset:", record.offset);

  if (
    typeof event.compressedData !== "string" ||
    typeof event.runId !== "string"
  ) {
    throw new Error("Invalid compression event payload");
  }

  // Convert Base64 back into the original binary Buffer.
  const compressedBuffer = Buffer.from(event.compressedData, "base64");

  if (compressedBuffer.length !== event.compressedSize) {
    throw new Error("Compressed data size mismatch");
  }

  // Store the compressed Buffer.
  const metadata = await putObject({
    bucket: "voltair-results",
    data: compressedBuffer,
    filename: event.filename,
    contentType: event.contentType,
  });

  console.log("\n--- Object Stored ---");
  console.log("Object ID:", metadata.objectId);
  console.log("Stored size:", metadata.size);

  // Publish storage completion.
  const storageRecord = await publishEvent(TOPIC, {
    type: "storage.completed",
    runId: event.runId,
    objectId: metadata.objectId,
    bucket: metadata.bucket,
    filename: metadata.filename,
    size: metadata.size,
    sourceOffset: record.offset,
  });

  console.log("\n--- Storage Event Published ---");
  console.log("Event offset:", storageRecord.offset);
  console.log("Object ID:", metadata.objectId);
}

async function main() {
  const consumer = createConsumer({
    consumerId: "object-storage",
    topic: TOPIC,
    onEvent: handleEvent,
  });

  await consumer.initialize();

  console.log("Voltair Storage Consumer is running.");
  console.log("Topic:", TOPIC);

  // Continuously check for new events.
  while (true) {
    try {
      const processed = await consumer.poll();

      if (processed === 0) {
        await new Promise((resolve) => setTimeout(resolve, 1000));
      }
    } catch (error) {
      console.error("Consumer error:", error.message);

      await new Promise((resolve) => setTimeout(resolve, 2000));
    }
  }
}

main().catch(console.error);
