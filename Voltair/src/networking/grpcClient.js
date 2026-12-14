const grpc = require("@grpc/grpc-js");
const protoLoader = require("@grpc/proto-loader");
const path = require("node:path");

const PROTO_PATH = path.join(__dirname, "../../proto/voltair.proto");

const packageDefinition = protoLoader.loadSync(PROTO_PATH, {
  keepCase: true,
  longs: String,
  enums: String,
  defaults: true,
  oneofs: true,
});

const proto = grpc.loadPackageDefinition(packageDefinition);

const client = new proto.voltair.VoltairService(
  "127.0.0.1:50051",
  grpc.credentials.createInsecure(),
);

client.getResult({ request_id: "voltair-test-001" }, (error, response) => {
  if (error) {
    console.error("gRPC error:", error.message);
    client.close();
    process.exitCode = 1;
    return;
  }

  console.log("\n========== GRPC CLIENT ==========\n");

  console.log("Request ID:", "voltair-test-001");
  console.log("Combined text:", response.combined_text);
  console.log("Restored text:", response.restored_text);

  console.log("Compressed data length:", response.compressed_data.length);

  console.log("Original size:", response.original_size);
  console.log("Compressed size:", response.compressed_size);
  console.log("ASCII sum:", response.ascii_sum);
  console.log("HTTP port:", response.http_port);

  const analytics = JSON.parse(response.analytics_json);

  console.log("\n--- Data Engineering ---");

  console.log("Hash join matches:", analytics.matchCount);
  console.log("Partitions:", analytics.partitionCount);

  console.log("Matches:", analytics.matches);

  console.log("\n========== GRPC TEST PASSED ==========\n");

  client.close();
});
