function calculatePort(text) {
  let asciiSum = 0;

  for (const character of text) {
    const value = character.codePointAt(0);

    if (value > 127) {
      throw new Error("Port calculation currently supports ASCII text only");
    }

    asciiSum += value;
  }

  const calculatedPort = asciiSum % 65535;

  // Port 0 means automatic port assignment.
  // We want a deterministic, explicitly selected port.
  const port = calculatedPort === 0 ? 49152 : calculatedPort;

  return {
    asciiSum,
    port,
  };
}

module.exports = calculatePort;
