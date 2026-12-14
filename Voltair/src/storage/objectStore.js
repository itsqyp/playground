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

// Retrieve metadata without reading the binary object.
async function getMetadata(bucket, objectId) {
  const { metadataPath } = getObjectPaths(bucket, objectId);

  const content = await fs.readFile(metadataPath, "utf8");

  return JSON.parse(content);
}

// List all objects in a bucket.
async function listObjects(bucket) {
  const bucketPath = getBucketPath(bucket);

  let files;

  try {
    files = await fs.readdir(bucketPath);
  } catch (error) {
    if (error.code === "ENOENT") {
      return [];
    }

    throw error;
  }

  const metadataFiles = files.filter((file) => file.endsWith(".json"));

  const objects = await Promise.all(
    metadataFiles.map(async (file) => {
      const filePath = path.join(bucketPath, file);
      const content = await fs.readFile(filePath, "utf8");

      return JSON.parse(content);
    }),
  );

  return objects;
}

// Delete an object's data and metadata.
async function deleteObject(bucket, objectId) {
  const { dataPath, metadataPath } = getObjectPaths(bucket, objectId);

  // Check that both files exist before deleting either.
  await fs.access(dataPath);
  await fs.access(metadataPath);

  await fs.rm(dataPath);
  await fs.rm(metadataPath);

  return {
    bucket,
    objectId,
    deleted: true,
  };
}

module.exports = {
  putObject,
  getObject,
  getMetadata,
  listObjects,
  deleteObject,
};
