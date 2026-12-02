#include <WebServer.h>
#include <WiFi.h>

namespace {

constexpr char kApSsid[] = "ESP32-Workshop";
constexpr char kApPassword[] = "esp32play";
constexpr uint8_t kLedPin = 2;
constexpr int kMaxNetworksToShow = 40;

WebServer server(80);
bool ledOn = false;
bool scanActive = false;

const char kPage[] PROGMEM = R"HTML(
<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="theme-color" content="#101827">
  <title>ESP32 Wi-Fi Field Kit</title>
  <style>
    :root { color-scheme: dark; font-family: system-ui, sans-serif; }
    * { box-sizing: border-box; }
    body { margin: 0; min-height: 100vh; padding: 24px; background: #101827; color: #edf3ff; }
    main { width: min(100%, 680px); margin: 0 auto; }
    .eyebrow { color: #65dec1; font-size: .8rem; font-weight: 700; letter-spacing: .14em; text-transform: uppercase; }
    h1 { margin: 8px 0; font-size: clamp(2rem, 8vw, 3rem); }
    .intro, .muted, .small { color: #9eacc2; }
    .intro { margin: 0 0 24px; }
    .card { padding: 22px; margin: 14px 0; border: 1px solid #29374d; border-radius: 18px; background: #182337; }
    .row { display: flex; justify-content: space-between; align-items: center; gap: 16px; }
    .label { color: #9eacc2; font-size: .9rem; }
    .value { font-size: 1.15rem; font-weight: 650; }
    h2 { margin: 0; font-size: 1.3rem; }
    button { padding: 12px 16px; border: 0; border-radius: 12px; background: #65dec1; color: #10211f; font: inherit; font-weight: 750; cursor: pointer; }
    button:disabled { opacity: .6; cursor: wait; }
    .primary { width: 100%; margin-top: 20px; }
    .grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 16px; }
    .meter { height: 7px; margin-top: 8px; overflow: hidden; border-radius: 8px; background: #29374d; }
    .meter span { display: block; height: 100%; border-radius: inherit; background: #65dec1; }
    .network { padding: 14px 0; border-top: 1px solid #29374d; }
    .network:first-child { border-top: 0; }
    .network-name { max-width: 65%; overflow-wrap: anywhere; font-weight: 650; }
    .network-meta { display: flex; justify-content: space-between; gap: 12px; margin-top: 6px; color: #9eacc2; font-size: .85rem; }
    .badge { color: #65dec1; font-size: .75rem; }
    .channels { display: grid; grid-template-columns: repeat(13, minmax(18px, 1fr)); gap: 5px; align-items: end; height: 112px; margin-top: 18px; }
    .channel { display: flex; height: 100%; flex-direction: column; justify-content: end; align-items: center; gap: 5px; color: #9eacc2; font-size: .68rem; }
    .channel-bar { width: 100%; min-height: 3px; border-radius: 4px 4px 0 0; background: #65dec1; }
    .small { font-size: .85rem; margin-top: 14px; }
    .led { width: 12px; height: 12px; display: inline-block; margin-right: 7px; border-radius: 50%; background: #58657a; vertical-align: -1px; }
    .led.on { background: #65dec1; box-shadow: 0 0 12px #65dec1; }
    @media (max-width: 440px) {
      body { padding: 18px; }
      .card { padding: 18px; }
      .grid { grid-template-columns: repeat(2, 1fr); }
      .channels { gap: 3px; }
    }
  </style>
</head>
<body>
  <main>
    <div class="eyebrow">ESP32 · portable Wi-Fi field kit</div>
    <h1>Wi-Fi Explorer</h1>
    <p class="intro">Scan nearby 2.4 GHz networks, compare signal strength, and spot busy channels.</p>
    <section class="card">
      <div class="row">
        <div>
          <div class="label">Nearby networks</div>
          <div class="value" id="networkCount">Ready to scan</div>
        </div>
        <button id="scan" type="button">Scan Wi-Fi</button>
      </div>
      <div class="small" id="scanMessage">A scan can briefly interrupt this Wi-Fi connection.</div>
      <div class="channels" id="channels" hidden></div>
    </section>
    <section class="card">
      <div class="row"><h2>Networks found</h2><span class="muted" id="sortHint"></span></div>
      <div id="networks" class="small">Tap “Scan Wi-Fi” to check the air around you.</div>
    </section>
    <section class="card grid">
      <div><div class="label">ESP32</div><div class="value" id="chip">—</div></div>
      <div><div class="label">CPU</div><div class="value"><span id="cpu">—</span> MHz</div></div>
      <div><div class="label">Uptime</div><div class="value" id="uptime">—</div></div>
      <div><div class="label">Free memory</div><div class="value"><span id="heap">—</span> KB</div></div>
      <div><div class="label">Connected devices</div><div class="value" id="clients">—</div></div>
      <div><div class="label">Onboard LED · GPIO 2</div><div class="value"><span id="ledDot" class="led"></span><span id="ledState">—</span></div></div>
    </section>
    <section class="card">
      <div class="row">
        <div><div class="label">Optional board check</div><div class="value">Onboard LED</div></div>
        <button id="toggle" type="button" disabled>Loading…</button>
      </div>
    </section>
    <p class="small">Use the network list to compare 2.4 GHz signal levels and choose a less crowded channel for your own router.</p>
  </main>
  <script>
    const $ = (id) => document.getElementById(id);
    let ledIsOn = false;
    async function refreshState() {
      try {
        const response = await fetch('/api/state');
        if (!response.ok) throw new Error('Status request failed');
        const state = await response.json();
        ledIsOn = state.led;
        $('ledDot').classList.toggle('on', ledIsOn);
        $('ledState').textContent = ledIsOn ? 'On' : 'Off';
        $('toggle').textContent = ledIsOn ? 'Turn off' : 'Turn on';
        $('toggle').disabled = false;
        $('chip').textContent = state.chip;
        $('cpu').textContent = state.cpuMHz;
        $('uptime').textContent = formatUptime(state.uptime);
        $('heap').textContent = Math.round(state.freeHeap / 1024);
        $('clients').textContent = state.clients;
      } catch (error) {
        $('ledState').textContent = 'Reconnecting…';
      }
    }
    function formatUptime(seconds) {
      const hours = Math.floor(seconds / 3600);
      const minutes = Math.floor((seconds % 3600) / 60);
      const remainder = seconds % 60;
      return hours ? `${hours}h ${minutes}m` : minutes ? `${minutes}m ${remainder}s` : `${remainder}s`;
    }
    function renderNetworks(networks) {
      const list = $('networks');
      list.replaceChildren();
      $('channels').replaceChildren();
      if (!networks.length) {
        list.textContent = 'No networks found. Try scanning again from closer to the routers.';
        $('channels').hidden = true;
        return;
      }

      const channelCounts = Array(14).fill(0);
      networks.forEach((network) => {
        if (network.channel >= 1 && network.channel <= 13) channelCounts[network.channel]++;
      });
      const maxCount = Math.max(...channelCounts.slice(1), 1);
      for (let channel = 1; channel <= 13; channel++) {
        const column = document.createElement('div');
        column.className = 'channel';
        const bar = document.createElement('div');
        bar.className = 'channel-bar';
        bar.style.height = `${Math.max(3, channelCounts[channel] / maxCount * 75)}px`;
        bar.title = `${channelCounts[channel]} network(s) on channel ${channel}`;
        const label = document.createElement('span');
        label.textContent = channel;
        column.append(bar, label);
        $('channels').append(column);
      }
      $('channels').hidden = false;
      $('sortHint').textContent = 'strongest first';
      networks.sort((a, b) => b.rssi - a.rssi);
      networks.forEach((network) => {
        const item = document.createElement('div');
        item.className = 'network';
        const row = document.createElement('div');
        row.className = 'row';
        const name = document.createElement('span');
        name.className = 'network-name';
        name.textContent = network.ssid || '(hidden network)';
        const signal = document.createElement('span');
        signal.className = 'value';
        signal.textContent = `${network.rssi} dBm`;
        row.append(name, signal);
        const meter = document.createElement('div');
        meter.className = 'meter';
        const fill = document.createElement('span');
        fill.style.width = `${Math.max(0, Math.min(100, 2 * (network.rssi + 100)))}%`;
        meter.append(fill);
        const meta = document.createElement('div');
        meta.className = 'network-meta';
        const channel = document.createElement('span');
        channel.textContent = `Channel ${network.channel}`;
        const security = document.createElement('span');
        security.textContent = network.open ? 'Open' : 'Secured';
        meta.append(channel, security);
        item.append(row, meter, meta);
        list.append(item);
      });
    }
    async function pollScan() {
      try {
        const response = await fetch('/api/scan');
        if (response.status === 202) {
          $('scanMessage').textContent = 'Scanning nearby Wi-Fi networks…';
          setTimeout(pollScan, 900);
          return;
        }
        if (!response.ok) throw new Error('Scan failed');
        const result = await response.json();
        if (result.status === 'idle') throw new Error('Scan stopped');
        $('networkCount').textContent = `${result.networks.length} found`;
        $('scanMessage').textContent = 'Scan complete. Compare the number of nearby networks on each channel.';
        $('scan').disabled = false;
        $('scan').textContent = 'Scan again';
        renderNetworks(result.networks);
      } catch (error) {
        $('scanMessage').textContent = 'Could not complete the scan. Please try again.';
        $('scan').disabled = false;
        $('scan').textContent = 'Try again';
      }
    }
    $('scan').addEventListener('click', async () => {
      $('scan').disabled = true;
      $('scan').textContent = 'Scanning…';
      $('networkCount').textContent = 'Scanning';
      $('scanMessage').textContent = 'Scanning nearby 2.4 GHz networks…';
      try {
        const response = await fetch('/api/scan', { method: 'POST' });
        if (!response.ok) throw new Error('Could not start scan');
        pollScan();
      } catch (error) {
        $('scanMessage').textContent = 'Could not start the scan. Please try again.';
        $('scan').disabled = false;
        $('scan').textContent = 'Try again';
      }
    });
    $('toggle').addEventListener('click', async () => {
      $('toggle').disabled = true;
      const body = new URLSearchParams({ on: ledIsOn ? '0' : '1' });
      try {
        const response = await fetch('/api/led', { method: 'POST', body });
        if (!response.ok) throw new Error('LED request failed');
        await refreshState();
      } catch (error) {
        $('toggle').disabled = false;
        $('ledState').textContent = 'Could not change';
      }
    });
    refreshState();
    setInterval(refreshState, 3000);
  </script>
</body>
</html>
)HTML";

void appendJsonString(String& json, const String& value) {
  static constexpr char kHex[] = "0123456789abcdef";
  json += '"';
  for (size_t i = 0; i < value.length(); i++) {
    const uint8_t character = static_cast<uint8_t>(value[i]);
    switch (character) {
      case '"':
        json += "\\\"";
        break;
      case '\\':
        json += "\\\\";
        break;
      case '\b':
        json += "\\b";
        break;
      case '\f':
        json += "\\f";
        break;
      case '\n':
        json += "\\n";
        break;
      case '\r':
        json += "\\r";
        break;
      case '\t':
        json += "\\t";
        break;
      default:
        if (character < 0x20) {
          json += "\\u00";
          json += kHex[character >> 4];
          json += kHex[character & 0x0f];
        } else {
          json += static_cast<char>(character);
        }
        break;
    }
  }
  json += '"';
}

void handleState() {
  String json;
  json.reserve(160);
  json = "{\"led\":";
  json += ledOn ? "true" : "false";
  json += ",\"uptime\":";
  json += String(millis() / 1000);
  json += ",\"freeHeap\":";
  json += String(ESP.getFreeHeap());
  json += ",\"chip\":";
  appendJsonString(json, ESP.getChipModel());
  json += ",\"cpuMHz\":";
  json += String(ESP.getCpuFreqMHz());
  json += ",\"clients\":";
  json += String(WiFi.softAPgetStationNum());
  json += "}";
  server.send(200, "application/json", json);
}

void handleScanStart() {
  if (scanActive) {
    server.send(202, "application/json", "{\"status\":\"scanning\"}");
    return;
  }

  WiFi.scanDelete();
  const int result = WiFi.scanNetworks(true, true);
  if (result == WIFI_SCAN_FAILED) {
    server.send(500, "application/json", "{\"error\":\"could not start scan\"}");
    return;
  }

  scanActive = true;
  server.send(202, "application/json", "{\"status\":\"scanning\"}");
}

void handleScanStatus() {
  if (!scanActive) {
    server.send(200, "application/json", "{\"status\":\"idle\"}");
    return;
  }

  const int networkCount = WiFi.scanComplete();
  if (networkCount == WIFI_SCAN_RUNNING) {
    server.send(202, "application/json", "{\"status\":\"scanning\"}");
    return;
  }
  if (networkCount == WIFI_SCAN_FAILED) {
    scanActive = false;
    WiFi.scanDelete();
    server.send(500, "application/json", "{\"error\":\"scan failed\"}");
    return;
  }

  String json;
  json.reserve(256 + min(networkCount, kMaxNetworksToShow) * 112);
  json = "{\"status\":\"complete\",\"networks\":[";
  const int networksToShow = min(networkCount, kMaxNetworksToShow);
  for (int i = 0; i < networksToShow; i++) {
    if (i > 0) {
      json += ',';
    }
    json += "{\"ssid\":";
    appendJsonString(json, WiFi.SSID(i));
    json += ",\"rssi\":";
    json += String(WiFi.RSSI(i));
    json += ",\"channel\":";
    json += String(WiFi.channel(i));
    json += ",\"open\":";
    json += WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "true" : "false";
    json += '}';
  }
  json += "]}";

  scanActive = false;
  WiFi.scanDelete();
  server.send(200, "application/json", json);
}

void handleLed() {
  const String value = server.arg("on");
  if (value != "0" && value != "1") {
    server.send(400, "application/json", "{\"error\":\"on must be 0 or 1\"}");
    return;
  }

  ledOn = value == "1";
  digitalWrite(kLedPin, ledOn ? HIGH : LOW);
  server.send(200, "application/json", "{\"led\":\"updated\"}");
}

void startAccessPoint() {
  WiFi.mode(WIFI_AP_STA);
  if (!WiFi.softAP(kApSsid, kApPassword)) {
    Serial.println("Could not start the Wi-Fi access point.");
    while (true) {
      delay(1000);
    }
  }

  Serial.print("Wi-Fi network: ");
  Serial.println(kApSsid);
  Serial.print("Dashboard: http://");
  Serial.println(WiFi.softAPIP());
}

}  // namespace

void setup() {
  Serial.begin(115200);
  pinMode(kLedPin, OUTPUT);
  digitalWrite(kLedPin, LOW);

  startAccessPoint();

  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", kPage);
  });
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/scan", HTTP_GET, handleScanStatus);
  server.on("/api/scan", HTTP_POST, handleScanStart);
  server.on("/api/led", HTTP_POST, handleLed);
  server.onNotFound([]() {
    server.send(404, "text/plain", "Not found");
  });
  server.begin();
}

void loop() {
  server.handleClient();
}
