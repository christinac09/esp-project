const path = require("path");
const express = require("express");
const mqtt = require("mqtt");

const app = express();
app.use(express.json());
app.use(express.static(path.join(__dirname, "public")));

const BROKER_URI = "mqtt://100.101.74.241";
const ALLOWED_LIGHTS = ["traffic_light1", "traffic_light2"];
const ALLOWED_COLORS = ["RED", "YELLOW", "GREEN"];

const state = {
  traffic_light1: "UNKNOWN",
  traffic_light2: "UNKNOWN",
};

const client = mqtt.connect(BROKER_URI);

client.on("connect", () => {
  console.log("Connected to MQTT broker");
  client.subscribe("traffic/traffic_light1");
  client.subscribe("traffic/traffic_light2");
});

client.on("message", (topic, payload) => {
  const value = payload.toString().trim();
  if (topic === "traffic/traffic_light1") state.traffic_light1 = value;
  if (topic === "traffic/traffic_light2") state.traffic_light2 = value;
});

app.get("/api/lights", (req, res) => {
  res.json(state);
});

app.post("/api/lights/:light/color", (req, res) => {
  const { light } = req.params;
  const { color } = req.body;

  if (!ALLOWED_LIGHTS.includes(light)) {
    return res.status(400).json({ error: "Unknown traffic light" });
  }
  if (!ALLOWED_COLORS.includes(color)) {
    return res.status(400).json({ error: "Invalid color" });
  }

  client.publish(`traffic/${light}/cmd`, color, { qos: 1 });
  res.json({ ok: true, light, command: color });
});

app.listen(3000, () => {
  console.log("Dashboard running at http://localhost:3000");
});
