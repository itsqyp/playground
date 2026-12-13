const SLOT_COUNT = 4;
const SLOT_SIZE = 4096;

// Control buffer layout:
// Index 0: Mutex lock
// Index 1-4: Slot states
// Index 5-8: Slot lengths

const LOCK_INDEX = 0;
const STATE_START = 1;
const LENGTH_START = STATE_START + SLOT_COUNT;

class MemoryPool {
  constructor() {
    this.controlBuffer = new SharedArrayBuffer(
      (1 + SLOT_COUNT * 2) * Int32Array.BYTES_PER_ELEMENT,
    );

    this.dataBuffer = new SharedArrayBuffer(SLOT_COUNT * SLOT_SIZE);

    this.control = new Int32Array(this.controlBuffer);
    this.data = new Uint8Array(this.dataBuffer);
  }

  getSharedResources() {
    return {
      controlBuffer: this.controlBuffer,
      dataBuffer: this.dataBuffer,
      slotCount: SLOT_COUNT,
      slotSize: SLOT_SIZE,
    };
  }

  readAndRelease(slot) {
    const stateIndex = STATE_START + slot;
    const lengthIndex = LENGTH_START + slot;

    if (Atomics.load(this.control, stateIndex) !== 2) {
      throw new Error("Memory slot is not ready");
    }

    const length = Atomics.load(this.control, lengthIndex);

    const start = slot * SLOT_SIZE;

    const result = Buffer.from(this.data.slice(start, start + length));

    // Release the slot for reuse.
    Atomics.store(this.control, lengthIndex, 0);
    Atomics.store(this.control, stateIndex, 0);

    return result;
  }
}

module.exports = MemoryPool;
