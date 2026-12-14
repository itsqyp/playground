function hashKey(key) {
  let hash = 5381;

  for (const character of key) {
    hash = (hash * 33 + character.codePointAt(0)) >>> 0;
  }

  return hash;
}

function getPartition(key, partitionCount) {
  return hashKey(key) % partitionCount;
}

function partitionRecords(records, partitionCount) {
  if (!Number.isInteger(partitionCount) || partitionCount < 1) {
    throw new Error("Partition count must be a positive integer");
  }

  const partitions = Array.from({ length: partitionCount }, () => []);

  for (const record of records) {
    const partition = getPartition(record.character, partitionCount);

    partitions[partition].push(record);
  }

  return partitions;
}

module.exports = {
  hashKey,
  getPartition,
  partitionRecords,
};
