const fs = require("fs/promises");
const path = require("path");

const TOPICS_DIRECTORY = path.join(__dirname, "../../data/topics");
// Tracks pending writes for each topic.
const writeQueues = new Map();

// Ensure the topic storage directory exists.
async function initialize() {
  await fs.mkdir(TOPICS_DIRECTORY, {
    recursive: true,
  });
}

// Validate topic names before using them as filenames.
function validateTopicName(topic) {
  if (typeof topic !== "string" || !/^[a-zA-Z0-9_-]+$/.test(topic)) {
    throw new Error("Invalid topic name");
  }
}

// Get the file path for a topic.
function getTopicPath(topic) {
  validateTopicName(topic);

  return path.join(TOPICS_DIRECTORY, `${topic}.log`);
}

// Create a topic if it doesn't already exist.
async function createTopic(topic) {
  await initialize();

  const filePath = getTopicPath(topic);

  const file = await fs.open(filePath, "a");
  await file.close();

  return {
    topic,
    filePath,
  };
}

// Append an event to a topic's log.
async function appendEvent(topic, event) {
  await createTopic(topic);

  const previousWrite = writeQueues.get(topic) || Promise.resolve();

  const currentWrite = previousWrite.then(async () => {
    const filePath = getTopicPath(topic);

    const events = await readEvents(topic);
    const offset = events.length;

    const record = {
      offset,
      timestamp: new Date().toISOString(),
      event,
    };

    await fs.appendFile(filePath, JSON.stringify(record) + "\n", "utf8");

    return record;
  });

  writeQueues.set(
    topic,
    currentWrite.catch(() => {}),
  );

  return currentWrite;
}
// Read all events from a topic.
async function readEvents(topic) {
  const filePath = getTopicPath(topic);

  try {
    const content = await fs.readFile(filePath, "utf8");

    if (!content.trim()) {
      return [];
    }

    return content
      .trimEnd()
      .split("\n")
      .map((line) => JSON.parse(line));
  } catch (error) {
    if (error.code === "ENOENT") {
      return [];
    }

    throw error;
  }
}

module.exports = {
  initialize,
  createTopic,
  appendEvent,
  readEvents,
};
