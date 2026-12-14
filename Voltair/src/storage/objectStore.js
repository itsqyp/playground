const fs = require("fs/promises");
const path = require("path");
const crypto = require("crypto");

const { createMetadata } = require("./metadata");

const OBJECTS_DIRECTORY = path.join(__dirname, "../../data/objects");

// Only allow simple bucket names.
function validateBucket(bucket) {
  if (typeof bucket !== "string" || !/^[a-zA-Z0-9_-]+$/.test(bucket)) {
    throw new Error("Invalid bucket name");
  }
}

// Validate object IDs before constructing file paths.
function validateObjectId(objectId) {
  if (typeof objectId !== "string" || !/^[a-f0-9-]{36}$/i.test(objectId)) {
    throw new Error("Invalid object ID");
  }
}

function getBucketPath(bucket) {
  validateBucket(bucket);

  return path.join(OBJECTS_DIRECTORY, bucket);
}

function getObjectPaths(bucket, objectId) {
  validateBucket(bucket);
  validateObjectId(objectId);

  const bucketPath = getBucketPath(bucket);

  return {
    dataPath: path.join(bucketPath, `${objectId}.blob`),
    metadataPath: path.join(bucketPath, `${objectId}.json`),
  };
}

// Store a new object.
async function putObject({
  bucket,
  data,
  filename = "object.bin",
  contentType = "application/octet-stream",
}) {
  if (!Buffer.isBuffer(data)) {
    throw new Error("Object data must be a Buffer");
  }

  const bucketPath = getBucketPath(bucket);

  await fs.mkdir(bucketPath, {
    recursive: true,
  });

  const objectId = crypto.randomUUID();

  const { dataPath, metadataPath } = getObjectPaths(bucket, objectId);

  const metadata = createMetadata({
    bucket,
    objectId,
    filename,
    contentType,
    size: data.length,
  });

  // Write the binary object.
  await fs.writeFile(dataPath, data, {
    flag: "wx",
  });

  try {
    // Write metadata separately.
    await fs.writeFile(metadataPath, JSON.stringify(metadata, null, 2), {
      flag: "wx",
    });
  } catch (error) {
    // Avoid leaving an orphaned object if metadata fails.
    await fs.rm(dataPath, { force: true });
    throw error;
  }

  return metadata;
}

// Retrieve an object's binary data.
async function getObject(bucket, objectId) {
  const { dataPath } = getObjectPaths(bucket, objectId);

  return fs.readFile(dataPath);
}

module.exports = {
  putObject,
  getObject,
};
