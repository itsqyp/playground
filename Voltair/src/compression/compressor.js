const zlib = require("node:zlib");

function compress(text) {
  return zlib.deflateSync(Buffer.from(text, "utf8"));
}

function decompress(buffer) {
  return zlib.inflateSync(buffer).toString("utf8");
}

module.exports = {
  compress,
  decompress,
};
