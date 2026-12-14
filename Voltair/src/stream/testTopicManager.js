const { createTopic, appendEvent, readEvents } = require("./topicManager");

async function main() {
  const topic = "voltair-events";

  await createTopic(topic);

  await appendEvent(topic, {
    type: "compression.started",
  });

  await appendEvent(topic, {
    type: "compression.completed",
    originalSize: 6,
    compressedSize: 14,
  });

  await appendEvent(topic, {
    type: "analytics.completed",
    matchCount: 2,
  });

  const events = await readEvents(topic);

  console.log("\n--- Stored Events ---");

  console.log(JSON.stringify(events, null, 2));
}

main().catch(console.error);
