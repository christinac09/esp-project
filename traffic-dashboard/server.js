const path = require("path");
const express = require("express");
const mqtt = require("mqtt");

const app = express();
app.use(express.static(path.join(__dirname, "public")));

//const BROKER_URI = "mqtt://100.101.74.222";
const BROKER_URI = "mqtt://192.168.1.176";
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
  const value = raw.trim().toUpperCase();
  const time = new Date().toISOString();

  console.log(
    `[${time}] MQTT received -> topic: "${topic}" | raw: "${raw}" | normalized: "${value}"`,
  );

  if (topic === "traffic/traffic_light1") {
    state.traffic_light1 = value || "UNKNOWN";
  } else if (topic === "traffic/traffic_light2") {
    state.traffic_light2 = value || "UNKNOWN";
  }
});

app.get("/api/lights", (req, res) => {
  res.json(state);
});

app.listen(3000, () => {
  console.log("Dashboard running at http://localhost:3000");
});
