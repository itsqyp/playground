const { partitionRecords } = require("./partitioner");

function hashJoin(leftRecords, rightRecords, partitionCount) {
  const leftPartitions = partitionRecords(leftRecords, partitionCount);

  const rightPartitions = partitionRecords(rightRecords, partitionCount);

  const matches = [];
  const partitionStats = [];

  for (let i = 0; i < partitionCount; i++) {
    const left = leftPartitions[i];
    const right = rightPartitions[i];

    // Build phase: create a hash table from the right dataset.
    const hashTable = new Map();

    for (const record of right) {
      const key = record.character;

      if (!hashTable.has(key)) {
        hashTable.set(key, []);
      }

      hashTable.get(key).push(record);
    }

    // Probe phase: search for matching keys from the left dataset.
    let partitionMatchCount = 0;

    for (const leftRecord of left) {
      const matchingRecords = hashTable.get(leftRecord.character) || [];

      for (const rightRecord of matchingRecords) {
        matches.push({
          character: leftRecord.character,
          leftPosition: leftRecord.position,
          rightPosition: rightRecord.position,
          partition: i,
        });

        partitionMatchCount++;
      }
    }

    partitionStats.push({
      partition: i,
      leftCount: left.length,
      rightCount: right.length,
      matchCount: partitionMatchCount,
    });
  }

  return {
    partitionCount,
    leftRecordCount: leftRecords.length,
    rightRecordCount: rightRecords.length,
    matchCount: matches.length,
    matches,
    partitions: partitionStats,
  };
}

module.exports = hashJoin;
