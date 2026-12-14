const http = require("node:http");

function startHttpServer(result, port) {
  const server = http.createServer((req, res) => {
    res.setHeader("Content-Type", "application/json");

    if (req.method === "GET" && req.url === "/") {
      res.writeHead(200);

      return res.end(
        JSON.stringify({
          message: "Voltair API is running",
          port,
        }),
      );
    }

    if (req.method === "GET" && req.url === "/result") {
      res.writeHead(200);

      return res.end(JSON.stringify(result));
    }

    res.writeHead(404);

    res.end(
      JSON.stringify({
        error: "Route not found",
      }),
    );
  });

  return new Promise((resolve, reject) => {
    server.once("error", reject);

    server.listen(port, "127.0.0.1", () => {
      server.removeListener("error", reject);

      console.log(`HTTP server running at http://127.0.0.1:${port}`);

      resolve(server);
    });
  });
}

module.exports = startHttpServer;
