const path = require("path");
const express = require("express");
const mqtt = require("mqtt");

const app = express();
app.use(express.static(path.join(__dirname, "public")));

const PORT = process.env.PORT || 3000;
const BROKER_URI = process.env.MQTT_BROKER_URL || "mqtt://localhost:1883";
const TOPICS = ["traffic/traffic_light1", "traffic/traffic_light2"];

const state = {
  traffic_light1: "UNKNOWN",
  traffic_light2: "UNKNOWN",
};

const client = mqtt.connect(BROKER_URI);

client.on("connect", () => {
  console.log("Connected to MQTT broker");
  client.subscribe(TOPICS, (err) => {
    if (err) {
      console.error("Subscribe error:", err.message);
    } else {
      console.log("Subscribed to:", TOPICS.join(", "));
    }
  });
});

client.on("message", (topic, payload) => {
  const raw = payload.toString();
  const time = new Date().toISOString();
  const value = raw.trim().toUpperCase(); // Normalize the value to uppercase for consistency

  console.log(`[${time}] MQTT received -> topic: "${topic}" | raw: "${raw}"`); // raw means the original message received from the MQTT broker before any processing

  if (topic === "traffic/traffic_light1") {
    state.traffic_light1 = value || "UNKNOWN";
  } else if (topic === "traffic/traffic_light2") {
    state.traffic_light2 = value || "UNKNOWN";
  }
});

app.get("/api/lights", (req, res) => {
  res.json(state);
});

app.listen(PORT, () => {
  console.log("Dashboard running at http://localhost:3000");
});
