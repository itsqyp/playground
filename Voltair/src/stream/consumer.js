const fs = require("fs/promises");
const path = require("path");

const DEFAULT_BROKER_URL = "http://127.0.0.1:7000";

const OFFSET_DIRECTORY = path.join(__dirname, "../../data/consumer-offsets");

function validateIdentifier(value, label) {
  if (typeof value !== "string" || !/^[a-zA-Z0-9_-]+$/.test(value)) {
    throw new Error(`Invalid ${label}`);
  }
}

function getOffsetPath(consumerId, topic) {
  validateIdentifier(consumerId, "consumer ID");
  validateIdentifier(topic, "topic");

  return path.join(OFFSET_DIRECTORY, `${consumerId}-${topic}.json`);
}

async function loadOffset(consumerId, topic) {
  const filePath = getOffsetPath(consumerId, topic);

  try {
    const content = await fs.readFile(filePath, "utf8");
    const saved = JSON.parse(content);

    if (!Number.isSafeInteger(saved.offset) || saved.offset < 0) {
      throw new Error("Invalid saved consumer offset");
    }

    return saved.offset;
  } catch (error) {
    if (error.code === "ENOENT") {
      return 0;
    }

    throw error;
  }
}

async function saveOffset(consumerId, topic, offset) {
  await fs.mkdir(OFFSET_DIRECTORY, {
    recursive: true,
  });

  const filePath = getOffsetPath(consumerId, topic);
  const temporaryPath = `${filePath}.tmp`;

  const data = {
    consumerId,
    topic,
    offset,
    updatedAt: new Date().toISOString(),
  };

  await fs.writeFile(temporaryPath, JSON.stringify(data, null, 2), "utf8");

  await fs.rename(temporaryPath, filePath);
}

function createConsumer({
  consumerId,
  topic,
  brokerUrl = DEFAULT_BROKER_URL,
  onEvent = async (record) => {
    console.log("Received:", record);
  },
}) {
  validateIdentifier(consumerId, "consumer ID");
  validateIdentifier(topic, "topic");

  let currentOffset = null;
  let polling = false;

  async function initialize() {
    currentOffset = await loadOffset(consumerId, topic);

    console.log(`[${consumerId}] Starting at offset ${currentOffset}`);
  }

  async function poll() {
    if (currentOffset === null) {
      throw new Error("Consumer has not been initialized");
    }

    if (polling) {
      throw new Error("Consumer is already polling");
    }

    polling = true;

    try {
      const response = await fetch(
        `${brokerUrl}/topics/${encodeURIComponent(topic)}/events?from=${currentOffset}`,
      );

      const result = await response.json();

      if (!response.ok) {
        throw new Error(
          result.error || `Broker returned HTTP ${response.status}`,
        );
      }

      if (!Array.isArray(result.events)) {
        throw new Error("Invalid broker response");
      }

      let processed = 0;

      for (const record of result.events) {
        if (
          !record ||
          !Number.isSafeInteger(record.offset) ||
          record.offset !== currentOffset
        ) {
          throw new Error(`Unexpected event offset. Expected ${currentOffset}`);
        }

        // Process the event before advancing the offset.
        await onEvent(record);

        // The next event to read.
        const nextOffset = record.offset + 1;

        // Persist progress before updating in-memory state.
        await saveOffset(consumerId, topic, nextOffset);

        currentOffset = nextOffset;
        processed++;
      }

      return processed;
    } finally {
      polling = false;
    }
  }

  return {
    initialize,
    poll,
    getOffset: () => currentOffset,
  };
}

module.exports = { createConsumer };
