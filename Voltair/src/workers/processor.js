const { parentPort, workerData } = require("node:worker_threads");
const zlib = require("node:zlib");

const Trie = require("../structures/Trie");

const { task, text, controlBuffer, dataBuffer, slotCount, slotSize } =
  workerData;

const control = new Int32Array(controlBuffer);
const sharedData = new Uint8Array(dataBuffer);

const LOCK_INDEX = 0;
const STATE_START = 1;
const LENGTH_START = STATE_START + slotCount;

// Acquire mutex
function acquireLock() {
  while (Atomics.compareExchange(control, LOCK_INDEX, 0, 1) !== 0) {
    Atomics.wait(control, LOCK_INDEX, 1);
  }
}

// Release mutex
function releaseLock() {
  Atomics.store(control, LOCK_INDEX, 0);
  Atomics.notify(control, LOCK_INDEX, 1);
}

// Write worker result into shared memory
function writeToPool(buffer) {
  if (buffer.length > slotSize) {
    throw new Error("Result exceeds memory slot capacity");
  }

  acquireLock();

  try {
    let slot = -1;

    for (let i = 0; i < slotCount; i++) {
      const stateIndex = STATE_START + i;

      if (Atomics.load(control, stateIndex) === 0) {
        slot = i;
        break;
      }
    }

    if (slot === -1) {
      throw new Error("No free memory slots available");
    }

    const start = slot * slotSize;

    // Reserve slot
    Atomics.store(control, STATE_START + slot, 1);

    // Write data
    sharedData.set(buffer, start);

    // Store metadata
    Atomics.store(control, LENGTH_START + slot, buffer.length);

    // Mark slot as ready
    Atomics.store(control, STATE_START + slot, 2);

    return slot;
  } finally {
    releaseLock();
  }
}

async function processTask() {
  let result;

  if (task === "trie") {
    const trie = new Trie();

    trie.insert(text);

    result = {
      search: trie.search(text),
      prefix: trie.startsWith("abbb"),
      storedText: text,
    };

    result = Buffer.from(JSON.stringify(result));
  } else if (task === "compression") {
    result = zlib.deflateSync(Buffer.from(text, "utf8"));
  } else {
    throw new Error(`Unknown task: ${task}`);
  }

  const slot = writeToPool(result);

  // Send only metadata, not the actual result.
  parentPort.postMessage({
    task,
    slot,
    length: result.length,
  });
}

processTask().catch((error) => {
  parentPort.postMessage({
    task,
    error: error.message,
  });
});
