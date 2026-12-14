const crypto = require("crypto");

function createMetadata({ bucket, objectId, filename, contentType, size }) {
  return {
    objectId,
    bucket,
    filename,
    contentType,
    size,
    createdAt: new Date().toISOString(),
  };
}

module.exports = { createMetadata };
