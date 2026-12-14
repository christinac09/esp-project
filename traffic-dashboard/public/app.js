const VALID_STATES = ["RED", "YELLOW", "GREEN"];

function renderLight(light, rawValue) {
  const normalized = String(rawValue || "UNKNOWN")
    .trim()
    .toUpperCase();
  const statusEl = document.getElementById(`status-${light}`);
  const cardEl = document.getElementById(`card-${light}`);

  if (statusEl) {
    statusEl.textContent = `State: ${normalized}`;
    statusEl.className = "status";
    if (VALID_STATES.includes(normalized)) {
      statusEl.classList.add(`state-${normalized.toLowerCase()}`);
    }
  }

  if (cardEl) {
    cardEl.querySelectorAll(".lamp").forEach((lamp) => {
      lamp.classList.toggle("active", lamp.dataset.color === normalized);
    });
  }
}

async function refreshStatus() {
  try {
    const res = await fetch("/api/lights");
    const data = await res.json();
    for (const [light, value] of Object.entries(data)) {
      renderLight(light, value);
    }
  } catch (err) {
    console.error("Failed to refresh light status:", err);
  }
}

refreshStatus();
setInterval(refreshStatus, 1000);
