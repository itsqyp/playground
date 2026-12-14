const { publishEvent } = require("./producer");
const { createConsumer } = require("./consumer");

const TOPIC = "voltair-events";

async function main() {
  // Create a producer's events.
  console.log("\n--- Publishing Events ---");

  await publishEvent(TOPIC, {
    type: "compression.started",
  });

  await publishEvent(TOPIC, {
    type: "compression.completed",
    originalSize: 6,
    compressedSize: 14,
  });

  await publishEvent(TOPIC, {
    type: "analytics.completed",
    matchCount: 2,
  });

  // Create an independent consumer.
  const consumer = createConsumer({
    consumerId: "analytics",
    topic: TOPIC,

    onEvent: async (record) => {
      console.log(`Processing offset ${record.offset}:`, record.event.type);
    },
  });

  await consumer.initialize();

  console.log("\n--- First Poll ---");

  const processed = await consumer.poll();

  console.log("Events processed:", processed);
  console.log("Next offset:", consumer.getOffset());

  console.log("\n--- Second Poll ---");

  const secondPoll = await consumer.poll();

  console.log("Events processed:", secondPoll);
  console.log("Next offset:", consumer.getOffset());
}

main().catch(console.error);
