const http = require("http");
const { initialize, appendEvent, readEvents } = require("./topicManager");

const PORT = 7000;
const MAX_BODY_SIZE = 1024 * 1024; // 1 MB

function sendJSON(response, statusCode, data) {
  response.writeHead(statusCode, {
    "Content-Type": "application/json",
  });

  response.end(JSON.stringify(data));
}

function readRequestBody(request) {
  return new Promise((resolve, reject) => {
    let body = "";
    let size = 0;

    request.on("data", (chunk) => {
      size += chunk.length;

      if (size > MAX_BODY_SIZE) {
        reject(new Error("Request body too large"));
        request.destroy();
        return;
      }

      body += chunk.toString("utf8");
    });

    request.on("end", () => {
      try {
        resolve(JSON.parse(body));
      } catch {
        reject(new Error("Invalid JSON body"));
      }
    });

    request.on("error", reject);
  });
}

async function handleRequest(request, response) {
  const url = new URL(
    request.url,
    `http://${request.headers.host || "localhost"}`,
  );

  // Health check
  if (request.method === "GET" && url.pathname === "/health") {
    return sendJSON(response, 200, {
      status: "ok",
      service: "Voltair Stream",
    });
  }

  // Publish event
  const publishMatch = url.pathname.match(
    /^\/topics\/([a-zA-Z0-9_-]+)\/events$/,
  );

  if (request.method === "POST" && publishMatch) {
    const topic = publishMatch[1];
    const body = await readRequestBody(request);

    if (
      !body ||
      typeof body !== "object" ||
      Array.isArray(body) ||
      !Object.hasOwn(body, "event")
    ) {
      return sendJSON(response, 400, {
        error: "Request must contain an event field",
      });
    }

    const record = await appendEvent(topic, body.event);

    return sendJSON(response, 201, {
      message: "Event published",
      record,
    });
  }

  // Read events
  const readMatch = url.pathname.match(/^\/topics\/([a-zA-Z0-9_-]+)\/events$/);

  if (request.method === "GET" && readMatch) {
    const topic = readMatch[1];
    const from = Number(url.searchParams.get("from") || 0);

    if (!Number.isSafeInteger(from) || from < 0) {
      return sendJSON(response, 400, {
        error: "Invalid offset",
      });
    }

    const allEvents = await readEvents(topic);

    const events = allEvents.filter((record) => record.offset >= from);

    return sendJSON(response, 200, {
      topic,
      count: events.length,
      events,
    });
  }

  return sendJSON(response, 404, {
    error: "Route not found",
  });
}

async function startBroker(port = PORT) {
  await initialize();

  const server = http.createServer(async (request, response) => {
    try {
      await handleRequest(request, response);
    } catch (error) {
      console.error("Broker error:", error.message);

      if (!response.headersSent) {
        sendJSON(response, 500, {
          error: "Internal broker error",
        });
      } else {
        response.destroy();
      }
    }
  });

  return new Promise((resolve, reject) => {
    server.once("error", reject);

    server.listen(port, "127.0.0.1", () => {
      console.log(
        `Voltair Stream broker listening on http://127.0.0.1:${port}`,
      );

      resolve(server);
    });
  });
}

// Allow this file to be run independently.
if (require.main === module) {
  startBroker().catch((error) => {
    console.error("Failed to start broker:", error);
    process.exitCode = 1;
  });
}

module.exports = { startBroker };
