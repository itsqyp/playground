const Ajv2020 = require("ajv/dist/2020").default;

const recordSchema = require("../../schemas/record.schema.json");
const analyticsSchema = require("../../schemas/analytics.schema.json");

const ajv = new Ajv2020({
  allErrors: true,
  strict: true,
});

const validateRecord = ajv.compile(recordSchema);
const validateAnalytics = ajv.compile(analyticsSchema);

function validateRecords(records) {
  for (const record of records) {
    if (!validateRecord(record)) {
      throw new Error(
        `Invalid record: ${JSON.stringify(record)}\n` +
          JSON.stringify(validateRecord.errors, null, 2),
      );
    }
  }

  return true;
}

function validateAnalyticsResult(result) {
  if (!validateAnalytics(result)) {
    throw new Error(
      "Invalid analytics result:\n" +
        JSON.stringify(validateAnalytics.errors, null, 2),
    );
  }

  return true;
}

module.exports = {
  validateRecords,
  validateAnalyticsResult,
};
