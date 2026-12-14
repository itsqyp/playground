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

function startGrpcServer(result, port = 50051) {
  const server = new grpc.Server();

  server.addService(proto.voltair.VoltairService.service, {
    GetResult: (call, callback) => {
      callback(null, {
        combined_text: result.combinedText,
        restored_text: result.restoredText,
        compressed_data: result.compressedData,
        original_size: result.originalSize,
        compressed_size: result.compressedSize,
        ascii_sum: result.asciiSum,
        http_port: result.httpPort,
        analytics_json: JSON.stringify(result.dataEngineering),
      });
    },
  });

  return new Promise((resolve, reject) => {
    server.bindAsync(
      `127.0.0.1:${port}`,
      grpc.ServerCredentials.createInsecure(),
      (error, boundPort) => {
        if (error) {
          reject(error);
          return;
        }

        console.log(`gRPC server running at 127.0.0.1:${boundPort}`);

        resolve(server);
      },
    );
  });
}

module.exports = startGrpcServer;
