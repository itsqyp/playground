const DEFAULT_BROKER_URL = "http://127.0.0.1:7000";

async function publishEvent(topic, event, brokerUrl = DEFAULT_BROKER_URL) {
  if (!topic || typeof topic !== "string") {
    throw new Error("A valid topic is required");
  }

  const response = await fetch(
    `${brokerUrl}/topics/${encodeURIComponent(topic)}/events`,
    {
      method: "POST",
      headers: {
        "Content-Type": "application/json",
      },
      body: JSON.stringify({ event }),
    },
  );

  const result = await response.json();

  if (!response.ok) {
    throw new Error(result.error || `Broker returned HTTP ${response.status}`);
  }

  return result.record;
}

module.exports = { publishEvent };
